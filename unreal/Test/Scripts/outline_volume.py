"""T-119 / T-141: the look volume of a level. ensure(eas) adds (or refreshes) an enabled, unbound PostProcessVolume named OutlineVolume that carries
the ink material instance /Game/Art/M3/MI_PP_Ink (built by build_t141_look.py: vehicle stencil outline + environment depth/normal ink lines + crease AO),
the ambient occlusion override and the colour grade; and, in the tunnels, a light ExponentialHeightFog (ensure_fog). Called by the tunnel map build scripts
so a rebuild keeps the look, and by add_m3_outline_volumes.py."""
import unreal

OUTLINE_MATERIAL = "/Game/Art/M3/MI_PP_Ink"
LABEL = "OutlineVolume"
FOG_LABEL = "LookHeightFog"


def ensure(eas):
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == LABEL:
            eas.destroy_actor(a)
    mat = unreal.load_asset(OUTLINE_MATERIAL)
    if mat is None:
        raise RuntimeError(OUTLINE_MATERIAL + " is missing: run build_t141_look.py first")
    v = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    v.set_actor_label(LABEL)
    v.set_editor_property("unbound", True)
    v.set_editor_property("enabled", True)
    v.set_editor_property("blend_weight", 1.0)
    s = v.get_editor_property("settings")
    wb = s.get_editor_property("weighted_blendables")
    wb.set_editor_property("array", [unreal.WeightedBlendable(weight=1.0, object=mat)])
    s.set_editor_property("weighted_blendables", wb)
    # Ambient occlusion (screen space; the ink material adds a depth crease AO for the unlit toon surfaces on top).
    s.set_editor_property("override_ambient_occlusion_intensity", True)
    s.set_editor_property("ambient_occlusion_intensity", 0.6)
    s.set_editor_property("override_ambient_occlusion_radius", True)
    s.set_editor_property("ambient_occlusion_radius", 120.0)
    # Colour grade toward concept frame 1: darker darks, more saturated olive / teal / sign colours.
    s.set_editor_property("override_color_saturation", True)
    s.set_editor_property("color_saturation", unreal.Vector4(1.15, 1.15, 1.15, 1.0))
    s.set_editor_property("override_color_contrast", True)
    s.set_editor_property("color_contrast", unreal.Vector4(1.1, 1.1, 1.1, 1.0))
    s.set_editor_property("override_color_gamma", True)
    s.set_editor_property("color_gamma", unreal.Vector4(1.0, 1.0, 1.0, 1.0))
    s.set_editor_property("override_color_gain", True)
    s.set_editor_property("color_gain", unreal.Vector4(0.9, 0.92, 0.92, 1.0))
    v.set_editor_property("settings", s)
    return v


def ensure_fog(eas, location):
    """Light distance haze: far ribs fade slightly toward the sky teal. Not volumetric, no directional inscattering."""
    for a in eas.get_all_level_actors():
        if a.get_actor_label() == FOG_LABEL:
            eas.destroy_actor(a)
    f = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, location)
    f.set_actor_label(FOG_LABEL)
    c = f.get_editor_property("component")
    c.set_editor_property("fog_density", 0.004)
    c.set_editor_property("fog_height_falloff", 0.0005)
    c.set_editor_property("fog_max_opacity", 0.4)
    c.set_editor_property("start_distance", 8000.0)
    c.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.15, 0.27, 0.27, 1.0))
    c.set_editor_property("directional_inscattering_luminance", unreal.LinearColor(0, 0, 0, 1))
    return f
