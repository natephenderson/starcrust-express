"""T-042: rewrite the TimerSec of every order in M1_Greybox from m1_layout.order_specs() (timer base speed is now the 5500 cm/s top speed).
Layout is untouched. Run: python tools/unreal/run_python.py unreal/Test/Scripts/set_order_timers.py"""
import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import m1_layout as L  # noqa: E402

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
les.load_level("/Game/Maps/M1_Greybox")
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
specs = L.order_specs()
for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.OrderDirector):
    orders = list(actor.get_editor_property("orders"))
    assert len(orders) == len(specs), (len(orders), len(specs))
    for o, (s, c, fare, timer, par) in zip(orders, specs):
        assert str(o.get_editor_property("shop_id")) == s and str(o.get_editor_property("customer_id")) == c
        unreal.log("order %s->%s timer %.2f -> %.2f" % (s, c, o.get_editor_property("timer_sec"), timer))
        o.set_editor_property("timer_sec", timer)
    actor.set_editor_property("orders", orders)
# Motion blur: lower any post process volume that overrides it above 0.2 (T-042).
for v in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.PostProcessVolume):
    s = v.get_editor_property("settings")
    if s.get_editor_property("override_motion_blur_amount") and s.get_editor_property("motion_blur_amount") > 0.2:
        s.set_editor_property("motion_blur_amount", 0.2)
        v.set_editor_property("settings", s)
        unreal.log("lowered motion blur on " + v.get_name())
les.save_current_level()
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log("ORDER TIMERS SAVED")
