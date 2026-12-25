"""In a separate editor process run /Game/FactoryBlockout -FactoryBuilder
-ExecutePythonScript=<path to this file> -unattended -dx11 -RenderOffScreen -nosound -multiprocess.
The Content Browser processes asset selection when its view is rendered.
Require both exit 0 and 'BuilderPalette PASSED'. No map is saved.
"""
import json
import math
import tempfile
from pathlib import Path

import unreal as u
import factory_builder as f


def verify():
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    world = editor.get_editor_world()
    assert world.get_path_name() == "/Game/FactoryBlockout.FactoryBlockout"
    assert u.ToolMenus.get().find_menu("LevelEditor.MainMenu.Tools.FactoryBuilder")
    tabs = u.get_editor_subsystem(u.EditorUtilitySubsystem)
    assert tabs.does_tab_exist("FactoryBuilder"), "Startup did not open the palette"
    f.run("show")
    f.run("frame")
    eye, view = editor.get_level_viewport_camera_info()
    assert abs(view.yaw + 37) < .1 and abs(view.pitch + 51) < .1
    u.log("BuilderPalette startup and overview verified")

    def select(actor):
        actors.set_selected_level_actors([actor])
        assert list(actors.get_selected_level_actors()) == [actor]

    def new_room(x):
        editor.set_level_viewport_camera_info(u.Vector(x - 1000, 0, 1000), u.Rotator(pitch=-45))
        placed = f.run("room")
        assert placed and abs(placed.get_actor_location().x - x + 600) < .1
        assert list(actors.get_selected_level_actors()) == [placed]
        return placed

    # Keep test rooms clear of the designer's layout, even when it has grown.
    east = max((a.get_actor_location().x + math.hypot(*f._xyz(a.get_editor_property("size")))
                for a in actors.get_all_level_actors() if isinstance(a, u.FactoryRoom)), default=0)
    base = round(east / 50) * 50 + 5000
    room = new_room(base)
    room.set_actor_rotation(u.Rotator(yaw=90), False)
    room.set_editor_properties({"size": u.Vector(1500, 900, 600), "north_offset": 75.0})
    origin = room.get_actor_location()
    f.run("ceiling")
    f.run("light")
    assert room.get_editor_property("ceiling") and not room.get_editor_property("light")
    for side, (dx, dy, opposite, _) in f.SIDES.items():
        select(room)
        if side == "west":
            f.run("window_west")
            assert f.run("attach_west") is None
            f.run("gate_west")
        target = f.run("attach_" + side)
        assert target and target != room
        expected = u.FactorySide.GATE if side == "west" else u.FactorySide.DOOR
        assert target.get_editor_property(opposite) == expected
        assert target.get_editor_property(opposite + "_offset") == room.get_editor_property(side + "_offset")
        assert room.get_editor_property(side) == expected
        p = target.get_actor_location()
        assert abs(p.x - (origin.x - dy * 900)) < .1 and abs(p.y - (origin.y + dx * 1500)) < .1
        assert target.get_editor_property("ceiling") and not target.get_editor_property("light")
        select(room)
        assert f.run("attach_" + side) is None
        f.run("wall_" + side)
        assert room.get_editor_property(side) == target.get_editor_property(opposite) == u.FactorySide.WALL
        f.run("door_" + side)
        assert room.get_editor_property(side) == target.get_editor_property(opposite) == u.FactorySide.DOOR
    select(room)
    stair = f.run("stair")
    walkway = f.run("walkway")
    assert walkway and walkway.get_editor_property("support_height") == 324
    assert abs(walkway.get_actor_location().z - stair.get_actor_location().z - 324) < .1
    assert abs(walkway.get_actor_location().y - stair.get_actor_location().y - 740) < .1
    for i, width in enumerate((1200, 400, 600, 1200)):
        test_room = new_room(base + 5000 + i*5000)
        test_room.set_editor_properties({"size": u.Vector(width, 600, 400), "ceiling": i != 3})
        f.run("stair")
        test_walk = f.run("walkway")
        length = test_walk.get_component_by_class(u.SplineComponent).get_spline_length()
        if i != 3:
            assert test_walk.get_actor_location().z + 220 <= 400
        assert test_walk.get_actor_location().x + length <= test_room.get_actor_location().x + width - 20
    u.log("BuilderPalette room connections, wall edits and stair clearance verified")

    baseline = len(f._requests())
    for name, dims in f.PROXIES.items():
        select(room)
        proxy = f.run(name)
        assert proxy and proxy.get_editor_property("kind").name.lower() == name
        assert tuple(f._xyz(proxy.get_editor_property("size"))) == dims
        if name == "crate":
            crate = proxy
    crate.set_editor_property("design_notes", "crane test – ä")
    key = crate.get_editor_property("asset_id")
    items = f.run("requests")
    assert key and len(items) == baseline + len(f.PROXIES)
    with tempfile.TemporaryDirectory() as output:
        destination = f._export(world, items, Path(output))
        data = json.loads(destination.read_text(encoding="utf-8"))
        assert data["map"] == world.get_path_name()
        assert any(i["id"] == key and i["notes"] == "crane test – ä" for i in data["requests"])
    select(crate)
    f.run("kit")
    for _ in range(10):
        yield
    folder = u.EditorUtilityLibrary.get_current_content_browser_path()
    u.log(f"BuilderPalette kit folder {folder}")
    mesh = u.load_asset(f.KIT + "/Crate")
    assert mesh
    u.EditorAssetLibrary.sync_browser_to_objects([mesh.get_path_name()])
    for _ in range(120):
        yield
        if list(u.EditorUtilityLibrary.get_selected_assets_of_class(u.StaticMesh)) == [mesh]:
            break
    assert f.run("replace") == crate and crate.get_editor_property("replacement") == mesh
    assert not any(item["id"] == key for item in f._requests())
    f.run("reset")
    assert not crate.get_editor_property("replacement") and crate.get_editor_property("asset_id") == key
    assert folder and folder.rstrip("/") == f.KIT
    u.log("BuilderPalette kit browser, mesh selection and restore verified")
    u.log("BuilderPalette PASSED")


def after_startup(_delta):
    global ticks
    ticks += 1
    if ticks < 15:
        return
    try:
        next(steps)
        return
    except StopIteration:
        pass
    except Exception:
        import traceback
        u.log_error(traceback.format_exc())
    u.unregister_slate_post_tick_callback(handle)
    u.EditorPythonScripting.set_keep_python_script_alive(False)


assert "-executepythonscript=" in u.SystemLibrary.get_command_line().lower() and u.SystemLibrary.is_unattended()
ticks = 0
steps = verify()
handle = u.register_slate_post_tick_callback(after_startup)
u.EditorPythonScripting.set_keep_python_script_alive(True)
