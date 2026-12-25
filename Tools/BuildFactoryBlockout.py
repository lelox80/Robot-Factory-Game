"""One-time template creation in an Unreal Python commandlet. Never rebuild a designer's map."""
import unreal as u

V = u.Vector
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
destination = "/Game/FactoryBlockout"
if u.EditorAssetLibrary.does_asset_exist(destination):
    raise RuntimeError("FactoryBlockout already exists. The builder never overwrites a level.")
if not levels.load_level("/Game/Workshop"):
    raise RuntimeError("Workshop not available")
display = {}
for actor in actors.get_all_level_actors():
    for tag in actor.tags:
        if str(tag) in ("QC_Aim", "QC_Hint", "QC_Menu"):
            c = actor.static_mesh_component
            display[str(tag)[3:]] = (c.static_mesh.get_path_name(), c.get_material(0).get_path_name())
assert len(display) == 3
for name in "Wall Floor Deck Beam Frame Column Rail Step Panel Machine Tank Crate Person Gate Window".split():
    assert u.load_asset("/Game/Kits/Architecture01/" + name), name
assert levels.new_level(destination, False)


def place(cls, label, xyz, folder="Example", yaw=0, pitch=0, **properties):
    a = actors.spawn_actor_from_class(cls, V(*xyz), u.Rotator(yaw=yaw, pitch=pitch))
    assert a, label
    a.set_actor_label(label)
    a.set_folder_path(folder)
    if properties:
        a.set_editor_properties(properties)
    return a


def marker(name, point, mesh="/Engine/BasicShapes/Cube", material=None):
    a = place(u.StaticMeshActor, name, point, "System/Display" if material else "System/Route")
    a.set_editor_property("tags", [u.Name("Kit_" + name)])
    c = a.static_mesh_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(u.load_asset(mesh))
    c.set_collision_profile_name("NoCollision")
    c.set_cast_shadow(False)
    if material:
        c.set_material(0, u.load_asset(material))
    else:
        a.set_actor_scale3d(V(.03, .03, .03))
        a.set_actor_hidden_in_game(True)


for i, (name, parts) in enumerate(display.items()):
    marker(name, (300, 600, -100 - 30*i), *parts)

place(u.PlayerStart, "Start", (300, 600, 100), "System")
marker("BuilderStart", (300, 600, 0))
marker("BuilderDoor", (1200, 600, 0))
marker("BuilderTop", (2420, 600, 324))
sun = place(u.DirectionalLight, "Work light", (400, 200, 1250), "System", yaw=35, pitch=-54)
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_intensity(2.4)
sky = place(u.SkyAtmosphere, "Daylight", (0, 0, 0), "System")
fill = place(u.SkyLight, "Ambient", (0, 0, 1200), "System")
fill.light_component.set_mobility(u.ComponentMobility.MOVABLE)
fill.light_component.set_intensity(1.0)

Side = u.FactorySide
place(u.FactoryRoom, "01  Entry", (0, 0, 0), "Example/Rooms",
      size=V(1200,1200,400), north=Side.DOOR, west=Side.WINDOW)
place(u.FactoryRoom, "02  Assembly hall", (1200,0,0), "Example/Rooms",
      size=V(1800,1200,650), south=Side.DOOR, east=Side.GATE)
place(u.FactoryRoom, "03  Stores", (1200,1200,0), "Example/Rooms",
      size=V(1800,800,400), west=Side.GATE, north=Side.WINDOW)
place(u.FactoryStair, "01  Stair to deck", (1500,600,0), "Example/Access")
walk = place(u.FactoryWalkway, "02  Service deck", (2240,600,324), "Example/Access")
line = walk.get_component_by_class(u.SplineComponent)
line.set_spline_points([V(0,0,0), V(410,0,0), V(410,390,0)], u.SplineCoordinateSpace.LOCAL, True)
line.set_override_construction_script(True)
walk.set_editor_property("support_height", 324.0)

for i, (kind, point, angle, dims, note) in enumerate([
    ("Person", (990,790,0), 180, (40,60,180), "Scale reference, 1.80 m."),
    ("Crate", (600,215,0), 0, (100,100,100), "Shipping crate."),
    ("Box", (875,265,0), 90, (240,160,205), "Reserved footprint for an electrical cabinet."),
    ("Machine", (1740,210,0), 90, (300,180,225), "Small press. Keep the operating side free."),
    ("Tank", (2750,1670,0), 180, (150,150,260), "Buffer tank with service access."),
    ("Crate", (1450,1660,0), 0, (100,100,100), "Packing area."),
]):
    place(u.FactoryPlaceholder, "Sample  " + kind + "  " + str(i+1), point, "Example/Placeholders",
          yaw=angle, size=V(*dims), kind=getattr(u.FactoryProxyKind,kind.upper()),
          asset_id="SAMPLE-%02d" % (i+1), design_notes=note)

actors.set_selected_level_actors([])
assert levels.save_current_level()
u.log("FACTORY BLOCKOUT CREATED")
