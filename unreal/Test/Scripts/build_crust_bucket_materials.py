"""Builds M_Cel, M_Cel_Glass, M_PP_Outline, a material instance per mesh slot (palette from docs/art-style.md),
assigns them to the four Crust Bucket static meshes, and saves everything. Re-runnable."""
import unreal

MEL = unreal.MaterialEditingLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
DIR = "/Game/Art/CrustBucket/Materials"
EAL.make_directory(DIR)


def hexcol(h, a=1.0):
    h = h.lstrip("#")
    r, g, b = (int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
    # Hex values are sRGB; material parameters are linear.
    lin = lambda c: ((c + 0.055) / 1.055) ** 2.4 if c > 0.04045 else c / 12.92
    return unreal.LinearColor(lin(r), lin(g), lin(b), a)


def new_material(name):
    path = f"{DIR}/{name}"
    if EAL.does_asset_exist(path):
        # Other assets (instances, maps) reference it, so it cannot be deleted; the existing graph is kept (see patch_glass).
        return unreal.load_asset(path)
    return AT.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())


class G:
    def __init__(self, mat):
        self.m, self.n = mat, 0

    def node(self, cls, **props):
        self.n += 1
        e = MEL.create_material_expression(self.m, cls, -1200 + (self.n % 8) * 180, (self.n // 8) * 160)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(self, a, b, to_input="", from_out=""):
        MEL.connect_material_expressions(a, from_out, b, to_input)

    def vec(self, name, col):
        return self.node(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=col)

    def sca(self, name, v):
        return self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)

    def mulc(self, a, c):
        e = self.node(unreal.MaterialExpressionMultiply, const_b=c)
        self.link(a, e, "A")
        return e

    def mul(self, a, b):
        e = self.node(unreal.MaterialExpressionMultiply)
        self.link(a, e, "A")
        self.link(b, e, "B")
        return e

    def addc(self, a, c):
        e = self.node(unreal.MaterialExpressionAdd, const_b=c)
        self.link(a, e, "A")
        return e

    def add(self, a, b):
        e = self.node(unreal.MaterialExpressionAdd)
        self.link(a, e, "A")
        self.link(b, e, "B")
        return e

    def un(self, cls, a):
        e = self.node(cls)
        self.link(a, e, "")
        return e

    def lerp(self, a, b, alpha):
        e = self.node(unreal.MaterialExpressionLinearInterpolate)
        self.link(a, e, "A")
        self.link(b, e, "B")
        self.link(alpha, e, "Alpha")
        return e


def ndotl(g, dir_name, dir_default):
    nrm = g.node(unreal.MaterialExpressionPixelNormalWS)
    ld = g.un(unreal.MaterialExpressionNormalize, g.vec(dir_name, dir_default))
    d = g.node(unreal.MaterialExpressionDotProduct)
    g.link(nrm, d, "A")
    g.link(ld, d, "B")
    return d


# ---------------- M_Cel: opaque, unlit, 3 hard light bands ----------------
cel_exists = EAL.does_asset_exist(f"{DIR}/M_Cel")
cel = new_material("M_Cel")
if not cel_exists:
    cel.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    g = G(cel)
    d = ndotl(g, "LightDir", unreal.LinearColor(0.45, -0.35, 0.82, 0))
    t = g.un(unreal.MaterialExpressionSaturate, g.addc(g.mulc(d, 0.5), 0.5))          # 0..1
    band = g.mulc(g.un(unreal.MaterialExpressionFloor, g.mulc(t, 2.999)), 0.5)       # 0, 0.5, 1 (three steps)
    light = g.lerp(g.sca("ShadeFloor", 0.55), g.node(unreal.MaterialExpressionConstant, r=1.0), band)
    lit = g.mul(g.vec("BaseColor", hexcol("#F39A1E")), light)
    glow = g.mul(g.vec("EmissiveColor", unreal.LinearColor(0, 0, 0, 1)), g.sca("EmissiveStrength", 0.0))
    out = g.add(lit, glow)
    MEL.connect_material_property(out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(cel)

# ---------------- M_Cel_Glass: flat translucent blue with one hard highlight ----------------
glass_exists = EAL.does_asset_exist(f"{DIR}/M_Cel_Glass")
glass = new_material("M_Cel_Glass")
if not glass_exists:
    glass.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    glass.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    glass.set_editor_property("two_sided", False)
    g = G(glass)
    d = ndotl(g, "HighlightDir", unreal.LinearColor(-0.3, 0.5, 0.8, 0))
    hl = g.un(unreal.MaterialExpressionSaturate, g.mulc(g.addc(d, -0.985), 1000.0))      # hard on/off highlight
    white = g.node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(1, 1, 1, 1))
    col = g.lerp(g.vec("BaseColor", hexcol("#91DCEF")), white, hl)
    opa = g.lerp(g.sca("Opacity", 0.08), g.node(unreal.MaterialExpressionConstant, r=0.95), hl)
    MEL.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(opa, "", unreal.MaterialProperty.MP_OPACITY)
    MEL.recompile_material(glass)

# Re-runs patch the existing glass graph in place (smaller highlight, clearer glass) instead of rebuilding it.
seen = set()
stack = [MEL.get_material_property_input_node(glass, unreal.MaterialProperty.MP_EMISSIVE_COLOR),
         MEL.get_material_property_input_node(glass, unreal.MaterialProperty.MP_OPACITY)]
while stack:
    e = stack.pop()
    if e is None or e.get_path_name() in seen:
        continue
    seen.add(e.get_path_name())
    if isinstance(e, unreal.MaterialExpressionAdd) and -0.999 < e.get_editor_property("const_b") < -0.85:
        e.set_editor_property("const_b", -0.985)
    if isinstance(e, unreal.MaterialExpressionScalarParameter) and str(e.get_editor_property("parameter_name")) == "Opacity":
        e.set_editor_property("default_value", 0.08)
    stack.extend(MEL.get_inputs_for_material_expression(glass, e))
# Edge-weighted opacity: nearly clear in the middle so Pip stays orange-red, more opaque at the rim so the dome still reads.
if True:
    top_opacity = MEL.get_material_property_input_node(glass, unreal.MaterialProperty.MP_OPACITY)
    if not isinstance(top_opacity, unreal.MaterialExpressionSaturate):
        gg = G(glass)
        fres = gg.node(unreal.MaterialExpressionFresnel, exponent=3.0, base_reflect_fraction=0.0)
        rim = gg.mul(fres, gg.sca("RimOpacity", 0.45))
        total = gg.un(unreal.MaterialExpressionSaturate, gg.add(top_opacity, rim))
        MEL.connect_material_property(total, "", unreal.MaterialProperty.MP_OPACITY)
glass.set_editor_property("two_sided", False)
MEL.recompile_material(glass)

# ---------------- M_PP_Outline: near-black screen-space outline from scene depth ----------------
pp_exists = EAL.does_asset_exist(f"{DIR}/M_PP_Outline")
pp = new_material("M_PP_Outline")
if not pp_exists:
    pp.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    pp.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    g = G(pp)
    code = """
    float2 px = View.ViewSizeAndInvSize.zw * Thickness * (View.ViewSizeAndInvSize.y / 1080.0);
    float dC = SceneTextureLookup(UV, 1, false).r;
    float dR = SceneTextureLookup(UV + float2(px.x, 0), 1, false).r;
    float dL = SceneTextureLookup(UV - float2(px.x, 0), 1, false).r;
    float dU = SceneTextureLookup(UV + float2(0, px.y), 1, false).r;
    float dD = SceneTextureLookup(UV - float2(0, px.y), 1, false).r;
    float edge = abs(dR + dL + dU + dD - 4.0 * dC) / max(dC, 1.0);
    edge = saturate((edge - Threshold) * 50.0);
    return lerp(SceneColor.rgb, OutlineColor.rgb, edge);
    """
    cu = g.node(unreal.MaterialExpressionCustom)
    names = ["UV", "SceneColor", "DepthDummy", "Thickness", "Threshold", "OutlineColor"]
    cu.set_editor_property("code", code)
    cu.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    cu.set_editor_property("description", "DepthOutline")
    ins = []
    for n in names:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", n)
        ins.append(ci)
    cu.set_editor_property("inputs", ins)
    sp = g.node(unreal.MaterialExpressionScreenPosition)
    sc = g.node(unreal.MaterialExpressionSceneTexture, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    sd = g.node(unreal.MaterialExpressionSceneTexture, scene_texture_id=unreal.SceneTextureId.PPI_SCENE_DEPTH)
    g.link(sp, cu, "UV", "ViewportUV")
    g.link(sc, cu, "SceneColor", "Color")
    g.link(sd, cu, "DepthDummy", "Color")
    g.link(g.sca("Thickness", 2.5), cu, "Thickness")
    g.link(g.sca("Threshold", 0.12), cu, "Threshold")
    g.link(g.vec("OutlineColor", hexcol("#1A1020")), cu, "OutlineColor")
    MEL.connect_material_property(cu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(pp)

# ---------------- Material instances per slot ----------------
# slot -> (parent, base hex, emissive hex or None, emissive strength)
SLOTS = {
    "M_CrustBucket_Hull": ("cel", "#F39A1E", None, 0),
    "M_CrustBucket_HullShade": ("cel", "#E97C1B", None, 0),
    "M_CrustBucket_HullTrim": ("cel", "#DB570E", None, 0),
    "M_CrustBucket_Interior": ("cel", "#8A3A12", None, 0),
    "M_CrustBucket_Seat": ("cel", "#C84226", None, 0),
    "M_CrustBucket_Stick": ("cel", "#7A6A8C", None, 0),
    "M_CrustBucket_ThrusterBody": ("cel", "#5E4B78", None, 0),
    "M_CrustBucket_ThrusterGlow": ("cel", "#FAEAAF", "#FAEAAF", 2.5),
    "M_CrustBucket_Dome": ("glass", "#91DCEF", None, 0),
    "M_CrustBucket_DomeRim": ("cel", "#DB570E", None, 0),
    "M_CrustBucket_Topper": ("cel", "#FACB2C", "#FACB2C", 1.2),
    "M_CrustBucket_TopperFrame": ("cel", "#DB570E", None, 0),
    "M_CrustBucket_EmblemRed": ("cel", "#C84226", "#C84226", 0.8),
    "M_CrustBucket_EmblemCheese": ("cel", "#FACB2C", "#FACB2C", 1.4),
    "M_Pip_Uniform": ("cel", "#DE663B", None, 0),
    "M_Pip_UniformRed": ("cel", "#C84226", None, 0),
    "M_Pip_Helmet": ("cel", "#E9E2D0", None, 0),
    "M_Pip_Visor": ("cel", "#2B6CB0", None, 0),
    "M_Pip_VisorSlice": ("cel", "#91DCEF", "#91DCEF", 0.6),
    "M_Pip_Skin": ("cel", "#F2B58F", None, 0),
    "M_Pip_Paper": ("cel", "#F7F1E1", None, 0),
}
parents = {"cel": cel, "glass": glass}
instances = {}
for slot, (parent, base, emi, strength) in SLOTS.items():
    name = "MI_" + slot.replace("M_", "", 1)
    path = f"{DIR}/{name}"
    if EAL.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = AT.create_asset(name, DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, parents[parent])
    MEL.set_material_instance_vector_parameter_value(mi, "BaseColor", hexcol(base))
    if emi:
        MEL.set_material_instance_vector_parameter_value(mi, "EmissiveColor", hexcol(emi))
        MEL.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", strength)
    EAL.save_asset(path)
    instances[slot] = mi

for mesh_name in ["SM_CrustBucket_Hull", "SM_CrustBucket_Dome", "SM_CrustBucket_Topper", "SM_Pip_Seated"]:
    mesh = unreal.load_asset(f"/Game/Art/CrustBucket/{mesh_name}")
    for i, sm in enumerate(mesh.static_materials):
        slot = str(sm.material_slot_name)
        if slot in instances:
            mesh.set_material(i, instances[slot])
        else:
            unreal.log_warning(f"no instance for slot {slot}")
    EAL.save_asset(f"/Game/Art/CrustBucket/{mesh_name}")

for p in ("M_Cel", "M_Cel_Glass", "M_PP_Outline"):
    EAL.save_asset(f"{DIR}/{p}")
unreal.log("MATERIALS DONE")
