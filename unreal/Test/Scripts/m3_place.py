"""T-126: places the M3 location art in a built tunnel: Plorzod's junction + launch ramp at the start, the exit bay (drop ring, capsule tower, lit customer capsule) at the end,
one set piece per Enforcer encounter (police gantry + garage, stakeout alcove + billboard, on-ramp side tube, roadblock barrier + cones).
Called by m3_dress.dress() after the encounters exist. Idempotent because both build scripts destroy every actor of the level first; everything here is computed, nothing is rolled.

Axis facts (FBX import flips the artist's Y): in Unreal mesh space the artist's +Y (forward, into the tunnel) is -Y. So:
  - centre-line / start / end pieces (junction, ramp, gantry, side tube, barrier, tower): mesh -Y = tunnel forward, +X = right, +Z = up   -> basis (Y = -forward, Z = up)
  - wall pieces (garage, alcove, billboard, signs): mesh +Y points at the wall, -Y into the tunnel                                       -> basis (Y = side * right, Z = up)
  - drop ring: its thin axis is Y, which lies along the tunnel                                                                         -> basis (Y = forward, Z = up)
Every piece is scaled by R / 6000 (the artist's reference tunnel is 60 m radius).
"""
import unreal

import m3_dress as D
from m3_dress import add, sub, mul, dot, cross, norm, tup, vec

KIT_R = 6000.0
WALL = 0.975                 # wall-plane radius share (same as the signs)
DECK_TOP = -3375.0           # deck surface under the centre line at R = 6000 (SM_Tunnel_Deck bounds)
# Along-tunnel offsets of the set pieces from their encounter's trigger (cm). Test windows: [trigger - 5000, trigger + 30000]; roadblock trigger + RoadblockAheadCm (45000) +- 8000.
GARAGE_AHEAD = 14000.0
GANTRY_AHEAD = 14000.0
GANTRY_MIN_BEHIND = 4000.0
ALCOVE_AHEAD = 16000.0
BILLBOARD_AHEAD = 8000.0
SIDETUBE_AHEAD = 12000.0
ROADBLOCK_AHEAD = 45000.0
BARRIER_RAISE = 2050.0       # cm, see place_roadblock: the lanes fly at the tube centre height, the artist's barrier stands on the deck
EXIT_TOWER_AHEAD = 22000.0
EXIT_TOWER_DROP = 1200.0

eas = D.eas


class Placer:
    def __init__(self, T, kit):
        self.T, self.kit, self.n = T, kit, 0

    def frame(self, d):
        d = max(0.0, min(self.T.L, d))
        c, f, r, u = (tup(x) for x in self.T.track.get_frame_vectors_at(d))
        return c, f, r, u, self.T.track.get_radius_at(d)

    def corners(self, mesh_name, pos, y, z, scale3):
        _m, (lo, hi) = self.kit.get(mesh_name)
        x = cross(y, z)
        out = []
        for i in range(8):
            lx = (hi[0] if i & 1 else lo[0]) * scale3[0]
            ly = (hi[1] if i & 2 else lo[1]) * scale3[1]
            lz = (hi[2] if i & 4 else lo[2]) * scale3[2]
            out.append(add(pos, add(add(mul(x, lx), mul(y, ly)), mul(z, lz))))
        ctr = mul(add(out[0], out[7]), 0.5)
        return out, ctr

    def piece(self, label, mesh_name, pos, y, z, scale3, tag=None, materials=None):
        mesh, _b = self.kit.get(mesh_name)
        rot = unreal.MathLibrary.make_rot_from_yz(vec(y), vec(z))
        a = eas.spawn_actor_from_class(unreal.StaticMeshActor, vec(pos), unreal.Rotator(0, 0, 0))
        a.set_actor_label(label)
        if tag:
            a.tags = [tag]
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        a.set_actor_rotation(rot, False)
        a.set_actor_scale3d(vec(scale3))
        D.no_collision(c)
        for slot, mat in (materials or {}).items():
            c.set_material(slot, mat)
        self.n += 1
        return a

    def clear_of_corridor(self, mesh_name, pos, y, z, scale3, out_dir):
        """Pushes a wall piece outward (out_dir) until its box is outside the flight corridor (the same rule Test.M3Place checks)."""
        for _ in range(60):
            corners, ctr = self.corners(mesh_name, pos, y, z, scale3)
            reach = max(D.length(sub(p, ctr)) for p in corners)
            if not self.T.hits_corridor(corners, ctr, reach):
                return pos
            pos = add(pos, mul(out_dir, 100.0))
        return pos

    # -------------------------------------------------------------- wall pieces
    def wall_piece(self, label, mesh_name, d, side, extra_out=0.0):
        c, f, r, u, R = self.frame(d)
        s = R / KIT_R
        sd = mul(r, side)
        pos = add(c, mul(sd, R * WALL + extra_out))
        pos = self.clear_of_corridor(mesh_name, pos, sd, u, (s, s, s), sd)
        return self.piece(label, mesh_name, pos, sd, u, (s, s, s))


def gather_encounters(track):
    out = []
    for a in eas.get_all_level_actors():
        if isinstance(a, unreal.EnforcerEncounter):
            w = a.get_editor_property("wave")
            entry = str(w.get_editor_property("entry")).split(".")[-1].split(":")[0]
            side = 1.0 if "RIGHT" in str(w.get_editor_property("side")) else -1.0
            out.append((a.get_editor_property("distance_cm"), entry, side))
    return sorted(out)


def zones(track):
    """Stretches where the wall is taken by a set piece: (d0, d1, side, 0 = both) so the signs keep off them, plus the start and end of the tunnel."""
    L = track.get_length_cm()
    z = [(0.0, 6000.0, 0.0), (L - 6000.0, L, 0.0)]
    for d, entry, side in gather_encounters(track):
        if entry == "STAKEOUT":
            z.append((d + BILLBOARD_AHEAD - 5000.0, d + ALCOVE_AHEAD + 4500.0, side))
        elif entry == "STATION":
            z.append((d + GARAGE_AHEAD - 5000.0, d + GARAGE_AHEAD + 5000.0, side))
        elif entry == "ON_RAMP":
            z.append((d + SIDETUBE_AHEAD - 6000.0, d + SIDETUBE_AHEAD + 6000.0, side))
    return z


def side_tube_distances(track):
    return [d + SIDETUBE_AHEAD for d, entry, _s in gather_encounters(track) if entry == "ON_RAMP"]


# ------------------------------------------------------------------ materials
def merge_road_materials():
    """The side tube's merge road and kerb: a purple road with yellow kerbs, so it reads against the olive deck (slots M_Enc_Road = 3, M_Enc_Kerb = 4)."""
    road = D.cel_instance("MI_M3_MergeRoad", "#5B2D8C")
    kerb = D.cel_instance("MI_M3_MergeKerb", "#FFC93C")
    return {3: road, 4: kerb}


# ------------------------------------------------------------------ the pieces
def place_junction(P):
    c, f, r, u, R = P.frame(0.0)
    s = R / KIT_R
    ground = DECK_TOP * s - 800.0 * s
    ramp_pos = add(add(c, mul(f, -8001.0 * s)), mul(u, ground))
    P.piece("Junction_LaunchRamp", "SM_Junction_LaunchRamp", ramp_pos, mul(f, -1), u, (s, s, s))
    shop_pos = add(ramp_pos, mul(f, -(1344.0 * s + 300.0)))
    P.piece("Junction_Shop", "SM_Junction_Shop", shop_pos, mul(f, -1), u, (s, s, s))


def place_exit_bay(P):
    L = P.T.L
    c, f, r, u, R = P.frame(L)
    s = R / KIT_R
    P.piece("ExitBay_DropRing", "SM_ExitBay_DropRing", add(c, mul(f, 400.0)), f, u, (s, s, s))
    pad = add(add(c, mul(f, -4500.0)), mul(u, DECK_TOP * s + 12.0))
    P.piece("ExitBay_Pad", "SM_ExitBay_Pad", pad, mul(f, -1), u, (s, s, s))
    tower = add(add(c, mul(f, EXIT_TOWER_AHEAD)), mul(u, -EXIT_TOWER_DROP))
    P.piece("ExitBay_Tower", "SM_ExitBay_Tower", tower, mul(f, -1), u, (s, s, s))
    P.piece("ExitBay_CustomerCapsule", "SM_ExitBay_CustomerCapsule", tower, mul(f, -1), u, (s, s, s))


def place_encounter_pieces(P):
    mats = merge_road_materials()
    for d, entry, side in gather_encounters(P.T.track):
        tag = f"{entry}_{int(d)}"
        if entry == "STAKEOUT":
            P.wall_piece(f"Alcove_{tag}", "SM_Stakeout_Alcove", d + ALCOVE_AHEAD, side)
            P.wall_piece(f"StakeoutBillboard_{tag}", "SM_Stakeout_Billboard", d + BILLBOARD_AHEAD, side)
        elif entry == "STATION":
            P.wall_piece(f"Garage_{tag}", "SM_Police_Garage", d + GARAGE_AHEAD, side)
            place_gantry(P, d, tag)
        elif entry == "ON_RAMP":
            c, f, r, u, R = P.frame(d + SIDETUBE_AHEAD)
            s = R / KIT_R
            P.piece(f"SideTube_{tag}", "SM_OnRamp_SideTube", c, mul(f, -1), u, (s * side, s, s), materials=mats)
        elif entry == "ROADBLOCK":
            place_roadblock(P, d + ROADBLOCK_AHEAD, tag)


def place_gantry(P, d, tag):
    """The gantry is centred on the lanes, its panel 40 m up: where the tunnel pinches it would come down into the flight corridor, so slide it back along the window until it clears."""
    ahead = GANTRY_AHEAD
    while True:
        c, f, r, u, R = P.frame(d + ahead)
        s = R / KIT_R
        corners, ctr = P.corners("SM_Police_Gantry", c, mul(f, -1), u, (s, s, s))
        reach = max(D.length(sub(p, ctr)) for p in corners)
        if not P.T.hits_corridor(corners, ctr, reach) or ahead <= -GANTRY_MIN_BEHIND:
            break
        ahead -= 1000.0
    return P.piece(f"Gantry_{tag}", "SM_Police_Gantry", c, mul(f, -1), u, (s, s, s))


def place_roadblock(P, d, tag):
    """The artist's barrier covers the two left lanes of the deck (x -46 .. -8 m, standing on the road), leaving the 22 m gap on the right. The flight lanes run at the tube's centre height,
    so a barrier on the deck would block nothing (and Test.M3Place wants it to block a lane): it is lifted so its box spans the lane height. The cones line the deck beside its right end."""
    c, f, r, u, R = P.frame(d)
    s = R / KIT_R
    P.piece(f"Roadblock_{tag}", "SM_Roadblock_Barrier", add(c, mul(u, BARRIER_RAISE)), mul(f, -1), u, (s, s, s))
    deck = add(c, mul(u, DECK_TOP * s))
    for k in range(5):   # a taper of cones on the blocked side, in front of the barrier's open end
        lat = -1250.0 - 380.0 * k
        back = 600.0 + 700.0 * k
        pos = add(add(deck, mul(r, lat)), mul(f, -back))
        P.piece(f"RoadblockCone_{tag}_{k}", "SM_Roadblock_Cone", pos, mul(f, -1), u, (s * 0.5, s * 0.5, s * 0.5))


def place_all(T, kit):
    P = Placer(T, kit)
    place_junction(P)
    place_exit_bay(P)
    place_encounter_pieces(P)
    unreal.log(f"M3 place: {P.n} location pieces")
    return P
