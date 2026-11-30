"""T-119: imports every FBX in art/export/ into /Game/Art/M3 (replace_existing, so it is re-runnable) and gives every mesh slot a toon material instance.

Headless:  python tools/unreal/run_python.py tools/unreal/import_art.py
Or inside an open editor's Python console:  exec(open(r"<game>/tools/unreal/import_art.py").read())

Materials: the FBX files are binary and carry the artist's hand-painted flat colours per slot (Diffuse, Emissive, EmissiveFactor, Opacity). They are read straight from the
file (no texture, no Unreal FBX material import) and turned into one instance per slot name under /Game/Art/M3/Materials:
  - vehicles, scrap, gate: instances of the cel master M_Cel (opaque, three light bands) or M_Cel_Glass (slots with Opacity < 1);
  - tunnel kit (SM_Tunnel_*): instances of the tunnel's own unlit glow material /Game/Art/T2/M_TunnelLit (colour, Glow). TunnelTrack makes a dynamic instance per slot at run time for the haze.
Re-running replaces the meshes and rewrites the instances. The outline post-process is made by Scripts/build_m3_outline.py (M_PP_Outline).
"""
import os
import struct

import unreal

DEST = "/Game/Art/M3"
MATDIR = DEST + "/Materials"
CEL = "/Game/Art/CrustBucket/Materials/M_Cel"
CEL_GLASS = "/Game/Art/CrustBucket/Materials/M_Cel_Glass"
TUNNEL_LIT = "/Game/Art/T2/M_TunnelLit"
EMISSIVE_SCALE = 0.5   # FBX EmissiveFactor (Blender emission strength) -> M_Cel EmissiveStrength (unlit, already bright): 4 -> 2

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()

project_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
game_root = os.path.normpath(project_dir)
while not os.path.exists(os.path.join(game_root, "game.json")):
    parent = os.path.dirname(game_root)
    if parent == game_root:
        raise RuntimeError("game.json not found above the Unreal project")
    game_root = parent
export_dir = os.path.join(game_root, "art", "export")


# ------------------------------------------------------------------ binary FBX material reader
def read_fbx_materials(path):
    """Returns {material name: {property: [values]}} from the Properties70 block of every Material node of a binary FBX."""
    d = open(path, "rb").read()
    if not d.startswith(b"Kaydara FBX Binary"):
        raise RuntimeError(path + " is not a binary FBX")
    big = struct.unpack_from("<I", d, 23)[0] >= 7500

    def node(pos):
        if big:
            end, n, plen, nl = struct.unpack_from("<QQQB", d, pos)
            pos += 25
        else:
            end, n, plen, nl = struct.unpack_from("<IIIB", d, pos)
            pos += 13
        if end == 0:
            return None, pos
        name = d[pos:pos + nl].decode()
        pos += nl
        props, p = [], pos
        for _ in range(n):
            t = chr(d[p])
            p += 1
            if t in "SR":
                ln = struct.unpack_from("<I", d, p)[0]
                p += 4
                props.append(d[p:p + ln].decode("latin1") if t == "S" else None)
                p += ln
            elif t == "D":
                props.append(struct.unpack_from("<d", d, p)[0]); p += 8
            elif t == "I":
                props.append(struct.unpack_from("<i", d, p)[0]); p += 4
            elif t == "L":
                props.append(struct.unpack_from("<q", d, p)[0]); p += 8
            elif t == "F":
                props.append(struct.unpack_from("<f", d, p)[0]); p += 4
            elif t == "Y":
                props.append(struct.unpack_from("<h", d, p)[0]); p += 2
            elif t == "C":
                props.append(d[p]); p += 1
            elif t in "fdlib":
                _, _, clen = struct.unpack_from("<III", d, p)
                p += 12 + clen
                props.append(None)
            else:
                raise RuntimeError("unknown FBX property type " + t)
        pos += plen
        kids = []
        while pos < end:
            k, pos = node(pos)
            if k is None:
                break
            kids.append(k)
        return (name, props, kids), end

    out = {}

    def walk(n):
        name, props, kids = n
        if name == "Material":
            props70 = {}
            for k in kids:
                if k[0] == "Properties70":
                    for pk in k[2]:
                        if pk[0] == "P":
                            props70[pk[1][0]] = pk[1][4:]
            out[props[1].split("\x00")[0]] = props70
        for k in kids:
            walk(k)

    pos = 27
    while pos < len(d):
        n, pos = node(pos)
        if n is None:
            break
        walk(n)
    return out


def slot_look(props):
    """(diffuse rgb, emissive rgb, emissive factor, opacity) of a slot; colours are linear in the file."""
    diffuse = tuple(props.get("DiffuseColor", [0.8, 0.8, 0.8])[:3])
    emissive = tuple(props.get("EmissiveColor", [0, 0, 0])[:3])
    factor = float(props.get("EmissiveFactor", [0.0])[0])
    opacity = float(props.get("Opacity", [1.0])[0])
    return diffuse, emissive, factor, opacity


# ------------------------------------------------------------------ import the meshes
fbx_files = sorted(n for n in os.listdir(export_dir) if n.lower().endswith(".fbx"))
tasks = []
for name in fbx_files:
    t = unreal.AssetImportTask()
    t.filename = os.path.join(export_dir, name)
    t.destination_path = DEST
    t.destination_name = os.path.splitext(name)[0]
    t.automated = True
    t.replace_existing = True
    t.replace_existing_settings = True
    t.save = True
    o = unreal.FbxImportUI()
    o.import_mesh = True
    o.import_materials = False
    o.import_textures = False
    o.import_as_skeletal = False
    o.import_animations = False
    o.static_mesh_import_data.set_editor_property("combine_meshes", True)
    o.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    t.options = o
    tasks.append(t)
AT.import_asset_tasks(tasks)

# ------------------------------------------------------------------ material instances, one per slot name
EAL.make_directory(MATDIR)
cel = unreal.load_asset(CEL)
glass = unreal.load_asset(CEL_GLASS)
tunnel_lit = unreal.load_asset(TUNNEL_LIT)
if not (cel and glass and tunnel_lit):
    raise RuntimeError("missing parent material: M_Cel / M_Cel_Glass (build_crust_bucket_materials.py) or M_TunnelLit (build_t2_tunnel_greybox.py)")

looks = {}      # slot name -> (look, is_kit)
for name in fbx_files:
    base = os.path.splitext(name)[0]
    kit = base.startswith("SM_Tunnel_")
    for slot, props in read_fbx_materials(os.path.join(export_dir, name)).items():
        look = slot_look(props)
        if slot in looks and looks[slot][0] != look:
            unreal.log_warning(f"slot {slot} differs between meshes; the first one read wins ({base})")
            continue
        looks.setdefault(slot, (look, kit))


def lin(c, a=1.0):
    return unreal.LinearColor(c[0], c[1], c[2], a)


instances = {}
for slot, ((diffuse, emissive, factor, opacity), kit) in sorted(looks.items()):
    mi_name = "MI_" + slot.replace("M_", "", 1)
    path = f"{MATDIR}/{mi_name}"
    mi = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(mi_name, MATDIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    if kit:
        MEL.set_material_instance_parent(mi, tunnel_lit)
        glowing = factor > 0.0
        MEL.set_material_instance_vector_parameter_value(mi, "Color", lin(emissive if glowing else diffuse))
        MEL.set_material_instance_scalar_parameter_value(mi, "Glow", factor if glowing else 1.0)
    elif opacity < 0.999:
        MEL.set_material_instance_parent(mi, glass)
        MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", lin(diffuse))
        MEL.set_material_instance_scalar_parameter_value(mi, "Opacity", max(0.04, opacity * 0.4))   # the glass master adds a rim fresnel on top of this
    else:
        MEL.set_material_instance_parent(mi, cel)
        MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", lin(diffuse))
        glowing = factor > 0.0
        MEL.set_material_instance_vector_parameter_value(mi, "EmissiveColor", lin(emissive if glowing else (0.0, 0.0, 0.0)))
        MEL.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", factor * EMISSIVE_SCALE if glowing else 0.0)
    EAL.save_asset(path)
    instances[slot] = mi

# The boost gate greys out while collected (ABoostGate swaps every slot to this).
dim_path = f"{MATDIR}/MI_Gate_Dim"
dim = unreal.load_asset(dim_path) if EAL.does_asset_exist(dim_path) else AT.create_asset("MI_Gate_Dim", MATDIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
MEL.set_material_instance_parent(dim, cel)
MEL.set_material_instance_vector_parameter_value(dim, "BaseColor", lin((0.12, 0.1, 0.1)))
MEL.set_material_instance_vector_parameter_value(dim, "EmissiveColor", lin((0.0, 0.0, 0.0)))
MEL.set_material_instance_scalar_parameter_value(dim, "EmissiveStrength", 0.0)
EAL.save_asset(dim_path)

# ------------------------------------------------------------------ assign
for name in fbx_files:
    base = os.path.splitext(name)[0]
    mesh = unreal.load_asset(f"{DEST}/{base}")
    if mesh is None:
        raise RuntimeError(f"{base} did not import")
    for i, sm in enumerate(mesh.static_materials):
        slot = str(sm.material_slot_name)
        if slot in instances:
            mesh.set_material(i, instances[slot])
        else:
            raise RuntimeError(f"{base}: no material instance for slot {slot}")
    EAL.save_asset(f"{DEST}/{base}")
    b = mesh.get_bounding_box()
    unreal.log(f"M3 mesh {base}: {len(mesh.static_materials)} slots, size {b.max.x - b.min.x:.0f} x {b.max.y - b.min.y:.0f} x {b.max.z - b.min.z:.0f} cm")
unreal.log(f"M3 ART IMPORTED: {len(fbx_files)} meshes, {len(instances)} material instances")
