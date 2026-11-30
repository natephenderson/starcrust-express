"""T-119: the vehicle outline in a level. ensure(eas) adds (or refreshes) an enabled, unbound PostProcessVolume named OutlineVolume that carries
/Game/Art/M3/M_PP_Outline (built by build_m3_outline.py). Called by the tunnel map build scripts so a rebuild keeps the outline, and by add_m3_outline_volumes.py."""
import unreal

OUTLINE_MATERIAL = "/Game/Art/M3/M_PP_Outline"
LABEL = "OutlineVolume"


def ensure(eas):
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == LABEL:
            eas.destroy_actor(a)
    mat = unreal.load_asset(OUTLINE_MATERIAL)
    if mat is None:
        raise RuntimeError(OUTLINE_MATERIAL + " is missing: run build_m3_outline.py first")
    v = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    v.set_actor_label(LABEL)
    v.set_editor_property("unbound", True)
    v.set_editor_property("enabled", True)
    v.set_editor_property("blend_weight", 1.0)
    s = v.get_editor_property("settings")
    wb = s.get_editor_property("weighted_blendables")
    wb.set_editor_property("array", [unreal.WeightedBlendable(weight=1.0, object=mat)])
    s.set_editor_property("weighted_blendables", wb)
    v.set_editor_property("settings", s)
    return v
