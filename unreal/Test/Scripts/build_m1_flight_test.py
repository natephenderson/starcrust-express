"""Builds /Game/Maps/M1_FlightTest: greybox flight sandbox with ACrustBucketGameMode and obstacles."""
import unreal

MAP = "/Game/Maps/M1_FlightTest"
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    unreal.EditorAssetLibrary.delete_asset(MAP)
unreal.EditorAssetLibrary.make_directory("/Game/Maps")
les.new_level(MAP)

def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0)):
    return eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(rot[2], rot[1], rot[0]))

sun = spawn(unreal.DirectionalLight, (0, 0, 2000), (0, -40, 200))
sun.set_actor_label("Sun")
sun.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("intensity", 8.0)
spawn(unreal.SkyAtmosphere).set_actor_label("SkyAtmosphere")
spawn(unreal.SkyLight, (0, 0, 3000)).set_actor_label("SkyLight")
spawn(unreal.ExponentialHeightFog).set_actor_label("Fog")
spawn(unreal.PlayerStart, (0, 0, 1000)).set_actor_label("DockStart")

cube = unreal.load_asset("/Engine/BasicShapes/Cube")
sphere = unreal.load_asset("/Engine/BasicShapes/Sphere")

def block(mesh, loc, scale, name):
    a = spawn(unreal.StaticMeshActor, loc)
    a.set_actor_label(name)
    a.static_mesh_component.set_static_mesh(mesh)
    a.set_actor_scale3d(unreal.Vector(*scale))
    a.static_mesh_component.set_mobility(unreal.ComponentMobility.STATIC)

# Ground slab and obstacles along the +X flight line from the start.
block(cube, (30000, 0, -200), (600, 200, 4), "Ground")
for i in range(8):
    x = 10000 + i * 4000
    y = 0 if i == 0 else ((i * 7) % 5 - 2) * 500
    z = 1000 + ((i * 3) % 3 - 1) * 300
    if i % 2 == 0:
        block(cube, (x, y, z), (10, 10, 25), f"Pillar_{i}")
    else:
        block(sphere, (x, y, z), (20, 20, 20), f"Ball_{i}")
block(cube, (60000, 0, 1000), (2, 150, 150), "FarWall")

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
gm = unreal.load_class(None, "/Script/Test.CrustBucketGameMode")
world.get_world_settings().set_editor_property("default_game_mode", gm)

les.save_current_level()
unreal.log("M1_FlightTest saved")
