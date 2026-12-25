"""Editor-only actions shared by the Factory Builder tab and Tools menu.

All dimensions are in centimetres. Room coordinates start at the south-west
corner on the finished floor. The level is never saved by these commands.
"""

import json
import math
from pathlib import Path

import unreal as u


KIT = "/Game/Kits/Architecture01"
OWNER = "THALOS.FactoryBuilder"
SIDES = {
    "north": (1, 0, "south", "+X"),
    "east": (0, 1, "west", "+Y"),
    "south": (-1, 0, "north", "-X"),
    "west": (0, -1, "east", "-Y"),
}
PROXIES = {
    "box": (300, 200, 250),
    "machine": (300, 180, 225),
    "crate": (100, 100, 100),
    "tank": (150, 150, 260),
    "person": (40, 60, 180),
}


class BuilderError(Exception):
    """Recoverable selection or placement problem."""


def register_menu():
    menus = u.ToolMenus.get()
    menus.unregister_owner_by_name(OWNER)
    tools = menus.extend_menu("LevelEditor.MainMenu.Tools")
    menu = tools.add_sub_menu(OWNER, "FactoryTools", "FactoryBuilder", "Factory Builder",
                              "Build and test modular rooms. Dimensions are in centimetres.")

    def item(target, section, action, label, tip):
        command = f"import factory_builder; factory_builder.run('{action}')"
        target.add_menu_entry(section, u.ToolMenuEntryExtensions.init_menu_entry(
            OWNER, action, label, tip, u.ToolMenuStringCommandType.PYTHON, "", command))

    item(menu, "Palette", "show", "Open builder", "Open the dockable Factory Builder tab.")
    item(menu, "Palette", "frame", "Frame blockout", "View all loaded rooms from above.")
    item(menu, "Palette", "kit", "Browse Architecture 01", "Show the editable kit in the Content Browser.")
    menu.add_section("Structure", "Structure")
    item(menu, "Structure", "room", "New room", "Aim at empty ground. Drag the Size handle to resize.")
    attach = menu.add_sub_menu(OWNER, "Structure", "Connect", "Attach room", "Select one room first.")
    sides = menu.add_sub_menu(OWNER, "Structure", "Walls", "Change wall", "Local directions of the selected room.")
    for side, (_, _, _, axis) in SIDES.items():
        name = f"{side.title()} ({axis})"
        item(attach, "Direction", "attach_" + side, name, "Extend the selected room with a matching doorway.")
        wall = sides.add_sub_menu(OWNER, "Direction", side, name, "Set this wall in the selected room.")
        for kind in ("door", "gate", "window", "open", "wall"):
            item(wall, "Surface", kind + "_" + side, kind.title(),
                 "Update this side and its matching wall in a flush attached room.")
    item(menu, "Structure", "ceiling", "Toggle ceiling", "Show or hide the selected room's ceiling.")
    item(menu, "Structure", "light", "Toggle room light", "Switch the selected room light on or off.")
    item(menu, "Structure", "stair", "Add stair", "Place a stair in the room or at the ground target.")
    item(menu, "Structure", "walkway", "Add walkway", "Start at the selected stair or place a separate walkway.")
    menu.add_section("Requests", "Asset requests")
    proxies = menu.add_sub_menu(OWNER, "Requests", "Proxies", "Add placeholder", "Set a footprint and design notes.")
    for kind in PROXIES:
        item(proxies, "Shapes", kind, kind.title(), "Place an editable placeholder. The arrow marks its front.")
    for action, label, tip in (
        ("requests", "List open requests", "Show outstanding placeholders in the loaded level."),
        ("export", "Export requests", "Write open asset requests to Saved/FactoryBuilder as JSON."),
        ("replace", "Use selected mesh", "Select a placeholder and one static mesh in the Content Browser."),
        ("reset", "Restore placeholder", "Remove the replacement mesh and keep all request details."),
    ):
        item(menu, "Requests", action, label, tip)
    menus.refresh_all_widgets()
    u.log("Factory Builder ready in Tools > Factory Builder")


def _actors():
    return u.get_editor_subsystem(u.EditorActorSubsystem)


def _selected(cls):
    selected = _actors().get_selected_level_actors()
    if len(selected) != 1 or not isinstance(selected[0], cls):
        name = "room" if cls == u.FactoryRoom else "placeholder"
        raise BuilderError(f"Select one Factory Builder {name} in the level first.")
    return selected[0]


def _xyz(v):
    return [v.x, v.y, v.z]


def _shift(origin, yaw, x, y, z=0):
    angle = math.radians(yaw)
    c, s = math.cos(angle), math.sin(angle)
    return u.Vector(origin.x + x*c - y*s, origin.y + x*s + y*c, origin.z + z)


def _check_transform(actor):
    rotation = actor.get_actor_rotation()
    if abs(rotation.pitch) > .01 or abs(rotation.roll) > .01 or any(
            abs(n - 1) > .0001 for n in _xyz(actor.get_actor_scale3d())):
        raise BuilderError("Use unit scale and yaw only. Resize the assembly in Details.")
    return actor.get_actor_location(), rotation.yaw


def _ground_target():
    """Snap the perspective view centre to a 50 cm grid on the base plane."""
    camera = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_level_viewport_camera_info()
    if not camera:
        return u.Vector()
    eye, rot = camera
    slope = math.tan(math.radians(rot.pitch))
    distance = -eye.z / slope if slope < -.01 and eye.z > 0 else 600
    p = _shift(eye, rot.yaw, min(distance, 50000), 0)
    return u.Vector(50 * round(p.x / 50), 50 * round(p.y / 50), 0)


def _corners(pos, yaw, size):
    return [_shift(pos, yaw, x, y) for x in (0, size.x) for y in (0, size.y)]


def _frame():
    points = []
    for room in _actors().get_all_level_actors():
        if isinstance(room, u.FactoryRoom):
            pos = room.get_actor_location()
            span = room.get_editor_property("size") * room.get_actor_scale3d()
            points.extend(_corners(pos, room.get_actor_rotation().yaw, span))
            points.append(u.Vector(pos.x, pos.y, pos.z + span.z))
    if not points:
        raise BuilderError("Add a room to frame the blockout.")
    axes = list(zip(*map(_xyz, points)))
    centre = u.Vector(*[(min(a) + max(a)) / 2 for a in axes])
    # Keep the sample's entrance in front, with an unobstructed view into the hall and stores.
    distance = 1.08 * math.sqrt(sum((max(a) - min(a)) ** 2 for a in axes))
    yaw, elevation = -37, 51
    pitch = math.radians(elevation)
    eye = _shift(centre, yaw, -distance * math.cos(pitch), 0, distance * math.sin(pitch))
    u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
        eye, u.Rotator(yaw=yaw, pitch=-elevation))


def frame_on_startup():
    """Wait for a live level viewport. Never change a different map or touch an actor."""
    attempts = 0

    def frame_once(_delta):
        nonlocal attempts
        attempts += 1
        if attempts < 5:
            return
        if attempts > 240 or u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor():
            u.unregister_slate_post_tick_callback(handle)
            return
        editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
        world = editor.get_editor_world()
        if (world and world.get_path_name() == "/Game/FactoryBlockout.FactoryBlockout"
                and editor.get_level_viewport_camera_info()):
            u.unregister_slate_post_tick_callback(handle)
            run("show")
            if any(isinstance(a, u.FactoryRoom) for a in _actors().get_all_level_actors()):
                _frame()
            u.log("Factory Builder startup view ready")

    handle = u.register_slate_post_tick_callback(frame_once)


def _overlap(a, b, yaw_a, yaw_b):
    # Project both rectangles onto the local axes of each. Shared edges are valid.
    for degrees in (yaw_a, yaw_a + 90, yaw_b, yaw_b + 90):
        angle = math.radians(degrees)
        c, s = math.cos(angle), math.sin(angle)
        p = [v.x*c + v.y*s for v in a]
        q = [v.x*c + v.y*s for v in b]
        if min(max(p), max(q)) - max(min(p), min(q)) < .1:
            return False
    return True


def _require_space(pos, yaw, size, source=None):
    target = _corners(pos, yaw, size)
    for room in _actors().get_all_level_actors():
        if room == source or not isinstance(room, u.FactoryRoom):
            continue
        at = room.get_actor_location()
        angle = room.get_actor_rotation().yaw
        span = room.get_editor_property("size") * room.get_actor_scale3d()
        if at.z >= pos.z + size.z or pos.z >= at.z + span.z:
            continue
        if _overlap(target, _corners(at, angle, span), yaw, angle):
            raise BuilderError(f"The room would overlap {room.get_actor_label()}. "
                               "Choose another side or aim at empty ground.")


def _spawn(cls, pos, yaw, **props):
    actor = _actors().spawn_actor_from_class(cls, pos, u.Rotator(yaw=yaw))
    if not actor:
        raise BuilderError("Could not place an actor. Check that the current level is editable.")
    if props:
        actor.modify()
        actor.set_editor_properties(props)
    _actors().set_selected_level_actors([actor])
    return actor


def _new_room():
    size = u.get_default_object(u.FactoryRoom).get_editor_property("size")
    pos = _shift(_ground_target(), 0, -size.x / 2, -size.y / 2)
    _require_space(pos, 0, size)
    return _spawn(u.FactoryRoom, pos, 0)


def _attach(room, side):
    pos, yaw = _check_transform(room)
    size = room.get_editor_property("size")
    x, y, opposite, _ = SIDES[side]
    target = _shift(pos, yaw, x*size.x, y*size.y)
    _require_space(target, yaw, size, room)
    opening = room.get_editor_property(side)
    if opening == u.FactorySide.WINDOW:
        raise BuilderError("This wall has a window. Change it to a door or choose another side.")
    offset = room.get_editor_property(side + "_offset")
    if opening == u.FactorySide.WALL:
        opening = u.FactorySide.DOOR
        offset = 0.0
    props = {"size": size, "ceiling": room.get_editor_property("ceiling"),
             "light": room.get_editor_property("light"), opposite: opening, opposite + "_offset": offset}
    new_room = _spawn(u.FactoryRoom, target, yaw, **props)
    room.modify()
    room.set_editor_properties({side: opening, side + "_offset": offset})
    return new_room


def _set_wall(room, side, opening):
    """Keep both halves of a flush shared wall in sync. Never overwrite a custom neighbour."""
    origin, yaw = _check_transform(room)
    size = room.get_editor_property("size")
    x, y, opposite, _ = SIDES[side]
    original = room.get_editor_property(side)
    offset = room.get_editor_property(side + "_offset")
    pairs = [(room, side)]
    for other in _actors().get_all_level_actors():
        if other == room or not isinstance(other, u.FactoryRoom):
            continue
        angle = other.get_actor_rotation().yaw
        if abs(math.remainder(angle - yaw, 360)) > .01:
            continue
        span = other.get_editor_property("size")
        goal = _shift(origin, yaw, x*(size.x if x > 0 else span.x), y*(size.y if y > 0 else span.y))
        if any(abs(a-b) > .1 for a, b in zip(_xyz(goal), _xyz(other.get_actor_location()))):
            continue
        if abs((size.y - span.y) if x else (size.x - span.x)) > .1:
            continue
        _check_transform(other)
        if other.get_editor_property(opposite) == original and abs(
                other.get_editor_property(opposite + "_offset") - offset) < .1:
            pairs.append((other, opposite))
    if len(pairs) > 2:
        raise BuilderError("More than one room meets this wall. Check for duplicate rooms.")
    for target, wall in pairs:
        target.modify()
        target.set_editor_property(wall, opening)


def _clearance(pos, yaw, width):
    """Free straight run from both sides of the footprint inside a room, plus headroom."""
    run = headroom = math.inf
    for room in _actors().get_all_level_actors():
        if not isinstance(room, u.FactoryRoom):
            continue
        at = room.get_actor_location()
        angle = room.get_actor_rotation().yaw
        size = room.get_editor_property("size") * room.get_actor_scale3d()
        p = _shift(u.Vector(), -angle, pos.x - at.x, pos.y - at.y)
        if not (0 <= p.x <= size.x and 0 <= p.y <= size.y and at.z <= pos.z <= at.z + size.z):
            continue
        if room.get_editor_property("ceiling"):
            headroom = min(headroom, at.z + size.z - pos.z - 220)
        along = _shift(u.Vector(), yaw - angle, 1, 0)
        # Width projected onto each room axis, plus the 20 cm wall and 5 cm clearance.
        for coordinate, span, travel, lateral in (
            (p.x, size.x, along.x, along.y), (p.y, size.y, along.y, along.x)
        ):
            margin = 25 + abs(lateral) * width / 2
            if coordinate < margin or coordinate > span - margin:
                raise BuilderError("Move the start away from the wall or use a wider room.")
            if abs(travel) > .0001:
                gap = span - coordinate if travel > 0 else coordinate
                run = min(run, (gap - margin) / abs(travel))
    return run, headroom


def _walkway(pos, yaw, width, rise, fixed=False):
    length, clearance = _clearance(pos, yaw, width)
    if fixed and rise > clearance:
        raise BuilderError("There is less than 220 cm of headroom. Lower the stair or raise the ceiling.")
    rise = min(rise, clearance)
    length = math.floor(min(length, 600) / 50) * 50
    if length < 100:
        raise BuilderError("Leave at least 1 m for the walkway. Shorten the stairs or move the start.")
    walk = _spawn(u.FactoryWalkway, _shift(pos, yaw, 0, 0, rise), yaw)
    if length < 600:
        spline = walk.get_component_by_class(u.SplineComponent)
        spline.modify()
        spline.set_spline_points([u.Vector(), u.Vector(length, 0, 0)], u.SplineCoordinateSpace.LOCAL, True)
        spline.set_override_construction_script(True)
    walk.modify()
    walk.set_editor_properties({"width": width, "support_height": rise})
    return walk


def _place(action):
    selected = _actors().get_selected_level_actors()
    anchor = selected[0] if len(selected) == 1 else None
    if action == "walkway" and isinstance(anchor, u.FactoryStair):
        pos, yaw = _check_transform(anchor)
        step_count = anchor.get_editor_property("step_count")
        run = step_count * anchor.get_editor_property("tread")
        rise = step_count * anchor.get_editor_property("rise")
        if anchor.get_editor_property("landing"):
            run += 200
        return _walkway(_shift(pos, yaw, run, 0), yaw, anchor.get_editor_property("width"), rise, True)
    if isinstance(anchor, u.FactoryRoom):
        pos, yaw = _check_transform(anchor)
        size = anchor.get_editor_property("size")
        pos = _shift(pos, yaw, size.x/2, size.y/2)
        if action in ("stair", "walkway"):
            pos = _shift(pos, yaw, -min(400, size.x/2 - 100), 0)
    else:
        pos, yaw = _ground_target(), 0
    if action == "stair":
        length, clearance = _clearance(pos, yaw, 200)
        # Reserve a landing and 1 m for the start of a connecting walkway where possible.
        landing = length >= 450
        run = length - (200 if landing else 0) - 100
        steps = math.floor(min(18, run / 30, clearance / 18))
        if steps < 1:
            raise BuilderError("Move the stair start farther from the wall or raise the ceiling.")
        return _spawn(u.FactoryStair, pos, yaw, step_count=steps, landing=landing)
    if action == "walkway":
        return _walkway(pos, yaw, 200, 324)
    return _spawn(u.FactoryPlaceholder, pos, yaw, size=u.Vector(*PROXIES[action]),
                  kind=getattr(u.FactoryProxyKind, action.upper()))


def _replace(actor, mesh):
    if mesh:
        span = _xyz(actor.get_editor_property("size"))
        actual = _xyz(mesh.get_bounds().box_extent)
        if any(abs(2*e - n) > max(1, n*.05) for e, n in zip(actual, span)):
            mode = "Fit the mesh to the request" if actor.get_editor_property("fit_to_size") else "Keep the original mesh size"
            message = ("Request    " + " × ".join(f"{n:g}" for n in span) + " cm\n"
                       "Mesh         " + " × ".join(f"{2*e:g}" for e in actual) + " cm\n\n"
                       + mode + "? Check the result in Play.")
            if u.EditorDialog.show_message("Size mismatch", message, u.AppMsgType.YES_NO) != u.AppReturnType.YES:
                return None
    actor.modify()
    actor.set_editor_property("replacement", mesh)
    return actor


def _requests():
    items = []
    seen = set()
    for a in _actors().get_all_level_actors():
        if not isinstance(a, u.FactoryPlaceholder) or a.get_editor_property("replacement"):
            continue
        key = a.get_editor_property("asset_id").strip()
        if not key or key.casefold() in seen:
            raise BuilderError(f"Set a unique Asset ID on {a.get_actor_label()} before exporting.")
        seen.add(key.casefold())
        r = a.get_actor_rotation()
        items.append({"id": key, "label": a.get_actor_label(),
                      "kind": a.get_editor_property("kind").name.title(),
                      "size_cm": _xyz(a.get_editor_property("size")),
                      "position_cm": _xyz(a.get_actor_location()),
                      "rotation_deg": {"yaw": r.yaw, "pitch": r.pitch, "roll": r.roll},
                      "scale": _xyz(a.get_actor_scale3d()),
                      "solid": a.get_editor_property("solid"),
                      "notes": a.get_editor_property("design_notes")})
    return sorted(items, key=lambda row: row["id"])


def _export(world, items, folder=None):
    if folder is None:
        folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "FactoryBuilder"
    folder.mkdir(parents=True, exist_ok=True)
    destination = folder / (world.get_name() + "-requests.json")
    payload = {"map": world.get_path_name(), "pivot": "bottom centre", "front": "+X", "requests": items}
    temporary = destination.with_suffix(".tmp")
    temporary.write_text(json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    temporary.replace(destination)
    return destination


def _message(text):
    u.log("Factory Builder | " + text)
    if not u.SystemLibrary.is_unattended():
        u.EditorDialog.show_message("Factory Builder", text, u.AppMsgType.OK)


def _edit(action):
    if action == "room":
        return _new_room()
    if action in PROXIES or action in ("stair", "walkway"):
        return _place(action)
    if action in ("replace", "reset"):
        actor = _selected(u.FactoryPlaceholder)
        if action == "reset":
            return _replace(actor, None)
        meshes = u.EditorUtilityLibrary.get_selected_assets_of_class(u.StaticMesh)
        if len(meshes) != 1:
            raise BuilderError("Select one Static Mesh in the Content Browser.")
        return _replace(actor, meshes[0])
    room = _selected(u.FactoryRoom)
    if action in ("ceiling", "light"):
        room.modify()
        room.set_editor_property(action, not room.get_editor_property(action))
    else:
        kind, side = action.split("_")
        if kind == "attach":
            return _attach(room, side)
        _set_wall(room, side, getattr(u.FactorySide, kind.upper()))
    return room


def run(action):
    """Return the affected actor or exported data for editor automation."""
    try:
        if u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor():
            raise BuilderError("Stop Play or Simulate before editing the level.")
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        if action == "show":
            return u.SystemLibrary.execute_console_command(world, "FactoryBuilder.Open")
        if action == "frame":
            return _frame()
        if action == "kit":
            return u.EditorUtilityLibrary.sync_browser_to_folders([KIT])
        if action in ("requests", "export"):
            items = _requests()
            if action == "export":
                path = _export(world, items)
                _message(f"Exported {len(items)} open requests.\n\n{path}")
                return path
            lines = [f"{i['id']}  ·  {i['kind']}  ·  {i['label']}" for i in items[:15]]
            if len(items) > len(lines):
                lines.append("Export requests to see all entries.")
            _message(f"Open requests in loaded level    {len(items)}\n\n" + "\n".join(lines))
            return items
        with u.ScopedEditorTransaction("Factory Builder · " + action.replace("_", " ").title()):
            return _edit(action)
    except (BuilderError, OSError) as exc:
        _message(str(exc))
        return None
