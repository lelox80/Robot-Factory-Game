"""Populate the Workshop extension from the installed kits. Run in an Unreal editor commandlet."""

from pathlib import Path
import unreal as u

V, R = u.Vector, u.Rotator
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()


def props(obj, **attrs):
    for k, v in attrs.items():
        obj.set_editor_property(k, v)


def load(path):
    asset = assets.load_asset(path)
    assert asset, path
    return asset


def kit(name):
    path = "/Game/Kits/Sandbox/" + name
    if not assets.does_asset_exist(path):
        src = Path(__file__).resolve().parents[1] / "AssetKits" / "Sandbox" / (name + ".fbx")
        assert src.exists(), src
        task = u.AssetImportTask()
        opts = u.FbxImportUI()
        props(
            opts,
            automated_import_should_detect_type=False,
            mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
            import_mesh=True,
            import_materials=False,
            import_textures=False,
            import_as_skeletal=False,
        )
        props(
            opts.static_mesh_import_data,
            combine_meshes=True,
            auto_generate_collision=False,
            generate_lightmap_u_vs=False,
        )
        props(
            task,
            filename=str(src),
            destination_path="/Game/Kits/Sandbox",
            automated=True,
            save=True,
            options=opts,
        )
        tools.import_asset_tasks([task])
        mesh = load(path)
        mesh.set_material(
            0, load("/Game/Factory/M_Foundry" if name == "SM_OpenAnnex" else "/Game/Arrival/Works/M_Yard")
        )
        assets.save_loaded_asset(mesh)
    return load(path)


meshes = {
    name: kit(name)
    for name in "SM_OpenAnnex Duct88 Duct102 LightTray Pallet60 Pallet105 Pallet155 Portal RoofTruss StrikePlate".split()
}
for k in "Slab600 Wall600 Column600 LooseStone Roller300 Manifold600 Rail200".split():
    meshes[k] = load("/Game/Kits/ServiceAccess/" + k)
for k in "FirstAid ToolCabinet Tin Flask EnamelCup".split():
    meshes[k] = load("/Game/Kits/Field/" + k)
meshes["Cube"] = load("/Engine/BasicShapes/Cube")
warm, green, red = [load("/Game/Factory/M_" + k) for k in ("Filament", "Status", "Stop")]
assert levels.load_level("/Game/Workshop")
all_actors = actors.get_all_level_actors()
old = {a.get_actor_label(): a for a in all_actors if a.get_actor_label().startswith("Lab04_")}
for a in all_actors:
    name = a.get_actor_label()
    if name.startswith("PC_SM_LineHall"):
        a.modify()
        a.static_mesh_component.modify()
        a.static_mesh_component.set_static_mesh(meshes["SM_OpenAnnex"])
    if name.startswith("PC_Annex_Barrier") and abs(a.get_actor_location().y - 2010) < 1:
        a.modify()
        a.set_actor_location(V(-700, 2010, 180), False, True)
        a.set_actor_scale3d(V(2, 0.2, 3.6))
counts = {}
group = "Shell"


def spawn(cls, name, x, y, z, yaw=0):
    counts[name] = counts.get(name, 0) + 1
    label = "Lab04_" + name + "_" + str(counts[name])
    a = old.pop(label, None)
    if a:
        a.modify()
        a.set_actor_location_and_rotation(V(x, y, z), R(yaw=yaw), False, True)
    else:
        a = actors.spawn_actor_from_class(cls, V(x, y, z), R(yaw=yaw))
    a.set_actor_label(label, True)
    a.set_folder_path("Sandbox/" + group)
    return a


def put(name, x, y, z, yaw=0, scale=(1, 1, 1), mat=None, tag="", solid=False, invisible=False):
    a = spawn(u.StaticMeshActor, tag or name, x, y, z, yaw)
    c = a.static_mesh_component
    c.modify()
    if tag:
        c.set_mobility(u.ComponentMobility.MOVABLE)
        props(a, tags=[u.Name("QC_" + tag)])
    c.set_static_mesh(meshes[name])
    a.set_actor_scale3d(V(*scale))
    c.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    c.set_cast_shadow(not invisible and not mat)
    if mat:
        c.set_material(0, mat)
    c.set_visibility(not invisible)
    if invisible:
        a.set_actor_hidden_in_game(True)
    return a


def block(x, y, z, w, d, h, tag=""):
    put("Cube", x, y, z, scale=(w / 100, d / 100, h / 100), solid=True, invisible=True, tag=tag)


def strip(x, y, z, w, d, h, mat=warm, tag=""):
    put("Cube", x, y, z, scale=(w / 100, d / 100, h / 100), mat=mat, tag=tag)


def mark(tag, x, y, z, yaw=0):
    put("Cube", x, y, z, yaw, scale=(0.02, 0.02, 0.02), tag=tag, invisible=True)


def light(x, y, z, r, power, color):
    c = spawn(u.PointLight, "Light", x, y, z).light_component
    c.modify()
    c.set_mobility(u.ComponentMobility.MOVABLE)
    props(
        c,
        use_inverse_squared_falloff=False,
        attenuation_radius=float(r),
        light_falloff_exponent=2.2,
        source_radius=6.0,
    )
    c.set_intensity(power)
    c.set_light_color(u.LinearColor(*color, 1))
    c.set_cast_shadows(False)


cold = (0.39, 0.68, 0.89)
hot = (1, 0.55, 0.24)
# A flush entrance in the pump room. The old west return remains in place.
block(-150, 2010, 180, 500, 20, 360)
block(-500, 2010, 433, 200, 30, 290)
put("Portal", -500, 2010, 0)
for y in (1978, 2042):
    strip(-500, y, 270, 120, 7, 9, green)
light(-500, 2080, 234, 420, 3.1, (0.22, 0.81, 0.62))
for x, w in [(-1075, 950), (225, 1250)]:
    block(x, 2010, 300, w, 20, 600)
    for i in range(2):
        put("Wall600", x - w / 4 + i * w / 2, 2000, 0, 90, (1, w / 1200, 1))
block(-350, 3200, -12, 2400, 2400, 24)
block(-350, 4410, 300, 2400, 20, 600)
for x in (-1560, 860):
    block(x, 3200, 300, 20, 2400, 600)
for x in (-1250, -650, -50, 550):
    put("Wall600", x, 4410, 0, 90)
    for y in (2300, 2900, 3500, 4100):
        put("Slab600", x, y, -1)
        put("Slab600", x, y, 612)
        put("RoofTruss", x, y, 575)
for x in (-1560, 860):
    for y in (2300, 2900, 3500, 4100):
        put("Wall600", x, y, 0)
for x in (-1470, -145, 775):
    for y in (2160, 3240, 4240):
        put("Column600", x, y, 0)
        block(x, y, 300, 76, 76, 600)
for x in (-1250, -650, -50, 550):
    put("Manifold600", x, 4200, 469)
for x in (-1060, -420, 340):
    for y in (2450, 3120, 3800):
        put("LightTray", x, y, 523)
        for offset in (-8, 8):
            strip(x, y + offset, 514, 205, 5, 4)
        light(x, y, 413, 770, 3.9, hot if x == -1060 or y == 3800 else cold)
group = "Crawl"
for y, h in ((2800, 102), (3350, 88)):
    put("Duct" + str(h), -1080, y, 0)
    block(-1080, y, h + 42, 230, 160, 84)
    for x in (-1185, -975):
        block(x, y, h / 2, 18, 16, h)
    for x in (-1150, -1010):
        strip(x, y - 82, h + 10, 32, 3, 5, green)
    light(-1080, y, 41, 178, 1.8, cold)
for x in (-1210, -950):
    for y in range(2580, 3630, 90):
        strip(x, y, 1, 4, 50, 1)
group = "Climb"
for x, y, h in [
    (-1300, 3950, 60),
    (-1070, 3950, 105),
    (-840, 3950, 155),
    (-610, 3950, 105),
    (-380, 3950, 60),
    (-847, 4110, 155),
    (-738, 2680, 105),
    (-735, 2810, 60),
]:
    put("Pallet" + str(h), x, y, 0)
    block(x, y, h / 2, 160, 130, h)
group = "Range"
for i, (x, y) in enumerate([(330, 3680), (49, 3880), (610, 4040)]):
    put("StrikePlate", x, y, 0)
    block(x, y - 7, 155, 100, 14, 102, "Target" + str(i))
    strip(x, y - 8, 215, 84, 8, 10, red, "Signal" + str(i))
    for xx in (x - 47, x + 47):
        block(xx, y, 50, 8, 10, 100)
    light(x, y - 100, 215, 265, 2.4, hot)
for x in (100, 320, 540):
    strip(x, 3050, 1, 190, 5, 1)
for x in (-40, 700):
    for y in range(3090, 4140, 100):
        strip(x, y, 1, 4, 66, 1)
for x in (230, 310, 390, 470):
    put("ToolCabinet", x, 2730, 0)
    block(x, 2730, 38, 76, 55, 76)
for i, (name, x, y, z) in enumerate(
    [
        ("Tin", 310, 2730, 83),
        ("EnamelCup", 376, 2718, 82),
        ("Flask", 234, 2734, 85),
        ("LooseStone", 453, 2736, 83),
        ("LooseStone", 498, 2850, 7),
        ("Tin", 119, 2916, 7),
        ("LooseStone", 342, 2960, 7),
        ("Flask", -856, 3012, 9),
    ]
):
    put(name, x, y, z, i * 49, tag="Throw" + str(i))
for i, (x, y) in enumerate([(-230, 2330), (-1280, 3570), (690, 2560)]):
    put("ToolCabinet", x, y, 0)
    block(x, y, 38, 76, 55, 76)
    put("FirstAid", x, y, 93, tag="Aid" + str(i))
    light(x, y - 56, 163, 231, 2, (0.47, 0.96, 0.72))
group = "Navigation"
for i, (x, y) in enumerate(
    [
        (-110, -170),
        (-335, -160),
        (-495, -70),
        (-495, 180),
        (-500, 520),
        (-500, 1290),
        (-573, 1820),
        (-500, 2240),
        (-441, 3480),
        (245, 3230),
        (-430, 3180),
        (-500, 2120),
        (-500, 1290),
        (-500, 520),
        (-495, 180),
        (-265, 210),
        (-73, 136),
        (-205, 15),
    ]
):
    mark("Patrol" + str(i), x, y, 0)
for name, x, y, yaw in [
    ("Arena", -500, 2210, 90),
    ("Crawl", -1080, 2490, 90),
    ("Climb", -853, 3550, 90),
    ("Range", 310, 2600, 90),
    ("Medical", -230, 2190, 90),
]:
    mark("Start" + name, x, y, 98, yaw)
bounds = spawn(u.NavMeshBoundsVolume, "Navigation", -350, 2000, 200)
bounds.set_actor_scale3d(V(14, 26, 4))
group = "Traversal"
# Append these modules after the original stations to preserve their numbered labels.
for x, y, layers in [(-732, 3220, [105, 105]), (-1340, 2440, [105, 60, 60])]:
    z = 0
    for height in layers:
        put("Pallet" + str(height), x, y, z)
        z += height
    block(x, y, z / 2, 160, 130, z)
    for side in (-1, 1):
        strip(x + side * 71, y - 66, z - 7, 10, 2, 4, green if z <= 210 else red)
for x, y, h in [(-236, 2670, 106), (505, 2370, 94)]:
    put("Rail200", x, y, 0, scale=(1, 1, h / 106))
    block(x, y, h / 2, 200, 10, h)
    for side in (-1, 1):
        strip(x + side * 91, y, h + 1, 11, 9, 2)
        for offset in (-126, -66, 66, 126):
            strip(x + side * 78, y + offset, 0.6, 3, 34, 1)
mark("StartHigh", -732, 2945, 98, 90)
mark("StartVault", -236, 3060, 98, -90)
mark("StartLimit", -1340, 2190, 98, 90)
assert not old, str(old)
# A commandlet reopening a map with existing bounds spawns an empty default navmesh.
# Keep the authored bounds and let the runtime generate its mesh as on the initial build.
for a in actors.get_all_level_actors():
    if isinstance(a, u.RecastNavMesh) and a.get_name() == "RecastNavMesh-Default":
        assert actors.destroy_actor(a)
assert levels.save_current_level()
u.log("LAB saved " + str(counts))
