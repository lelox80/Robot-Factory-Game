"""Build the example terminal kit and place one editable terminal in Workshop.
UE Python commandlet; use -VerifyTerminal to inspect saved assets without writing.
"""
from pathlib import Path
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
KIT = ROOT / "AssetKits" / "Terminal"
AUDIO = ROOT.parent / "work" / "WorkshopTerminalAudio"
DEST = "/Game/Kits/Terminal"
MAP = "/Game/Workshop"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
editor = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
verify = "-verifyterminal" in u.SystemLibrary.get_command_line().lower()
audio_only = "-terminalaudioonly" in u.SystemLibrary.get_command_line().lower()
art_only = "-terminalartonly" in u.SystemLibrary.get_command_line().lower()
HEADER = "LINE 03"
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == ROOT / "ProductionContinues"


def props(obj, **settings):
    for key, value in settings.items():
        obj.set_editor_property(key, value)
    return obj


def save(asset):
    assert assets.save_loaded_asset(asset, only_if_is_dirty=False), asset


def source(file, local=False):
    dest = DEST + ("/Local" if local else "")
    task = props(u.AssetImportTask(), filename=str(file), destination_path=dest,
                 destination_name=file.stem, automated=True, save=False,
                 replace_existing=True, replace_existing_settings=True)
    if file.suffix == ".fbx":
        opts = props(u.FbxImportUI(), automated_import_should_detect_type=False,
                     mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                     import_mesh=True, import_materials=False,
                     import_textures=False, import_as_skeletal=False)
        props(opts.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False,
              generate_lightmap_u_vs=False)
        task.options = opts
    if file.suffix == ".png":
        task.factory = u.TextureFactory()
    tools.import_asset_tasks([task])
    assert task.imported_object_paths, file.name
    asset = assets.load_asset(dest + "/" + file.stem)
    assert asset
    save(asset)
    return asset


def case_texture():
    texture = source(KIT / "T_TerminalCase.png")
    # Keep the JPEG-baked texels distinct at reading distance. Retain mips for long shots.
    props(texture, filter=u.TextureFilter.TF_NEAREST,
          mip_gen_settings=u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
    save(texture)
    return texture


def case_mesh():
    texture = case_texture()
    mesh = source(KIT / "SM_TerminalCase.fbx")
    name = "M_TerminalCase"
    if assets.does_asset_exist(DEST + "/" + name):
        mat = assets.load_asset(DEST + "/" + name)
    else:
        mat = tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
        lib = u.MaterialEditingLibrary
        tex = lib.create_material_expression(mat, u.MaterialExpressionTextureSample, -420, -180)
        tex.texture = texture
        assert lib.connect_material_property(tex, "RGB", u.MaterialProperty.MP_BASE_COLOR)
        for y, value, slot in ((160, .68, u.MaterialProperty.MP_ROUGHNESS),
                               (320, .12, u.MaterialProperty.MP_METALLIC)):
            node = lib.create_material_expression(mat, u.MaterialExpressionConstant, -320, y)
            node.set_editor_property("r", value)
            assert lib.connect_material_property(node, "", slot)
        # NullRHI commandlets persist the graph. The renderer compiles it on load.
        save(mat)
    mesh.set_material(0, mat)
    save(mesh)
    return mesh


def choice(label, target="None", command="None"):
    return props(u.TerminalChoice(), label=label, destination=target, command=command)


def page(key, heading, body, choices, clip=None):
    assert len(body.splitlines()) <= 3
    p = props(u.TerminalPage(), page_id=key, heading=heading, body=body, choices=choices)
    if clip:
        p.set_editor_property("recording", clip)
    return p


def example():
    call = source(AUDIO / "A_LineMessage.wav", True)
    tape = source(AUDIO / "A_ShiftTape.wav", True)
    back = choice("BACK", "Home")
    archive = choice("BACK TO RECORDINGS", "Archive")
    pages = [
        page("Home", "NIGHT SHIFT", "Inspection bay   /   K03\n{phase}",
             [choice("MESSAGES{unread}", "Message"), choice("RECORDINGS", "Archive"),
              choice("LINE CONTROL", "Control")]),
        page("Message", "03:26   /   INCOMING", "Can you still hear the rain\nfrom that desk?",
             [choice("Yes. Why?", "Rain"), choice("Who is this?", "Who"), back]),
        page("Rain", "03:26   /   INCOMING", "I used to take my breaks there.\nThe roof made it sound twice\nas loud.",
             [choice("Where are you now?", "Where"), choice("Who is this?", "Who"), back]),
        page("Who", "03:27   /   INCOMING", "My mug is still on the shelf.\nThe one with the chip in it.",
             [choice("Where are you now?", "Where"), choice("I can hear the rain.", "Rain"), back]),
        page("Where", "03:28   /   INCOMING", "I don't know.\nPlease don't close the terminal.",
             [choice("Can I help?", "Help"), choice("Read first message", "Message"), back]),
        page("Help", "03:28   /   INCOMING", "Check the last shift recording.\nThe counter was right.",
             [choice("OPEN SHIFT LOG", "Tape"), choice("Read first message", "Message"), back]),
        page("Archive", "RECORDINGS", "Inspection bay   /   K03\n2 recordings on file",
             [choice("03:21   /   VOICE MESSAGE", "Call"), choice("03:24   /   SHIFT LOG", "Tape"), back]),
        page("Call", "03:21   /   LINE 03", "Dispatch, this is line three.\nHold the belt. I can still hear\nsomeone in the inspection bay.",
             [archive], call),
        page("Tape", "03:24   /   SHIFT LOG", "Night shift log. The line was\nempty at 03:20. The counter logged\none more head at 03:21.",
             [archive], tape),
        page("Control", "INSPECTION LINE", "{phase}\nTest runs skip grading.",
             [choice("{motion}", command="Hold"), choice("{cycle}", command="TestRun"), back]),
    ]
    name = "DA_WorkshopLine"
    if assets.does_asset_exist(DEST + "/" + name):
        program = assets.load_asset(DEST + "/" + name)
    else:
        factory = props(u.DataAssetFactory(), data_asset_class=u.TerminalProgram)
        program = tools.create_asset(name, DEST, u.TerminalProgram, factory)
    props(program, header=HEADER, pages=pages)
    save(program)
    return program


def check(machine):
    program = machine.get_editor_property("program")
    pages = program.get_editor_property("pages")
    ids = {str(p.page_id) for p in pages}
    assert len(pages) == len(ids) == 10 and str(pages[0].page_id) == "Home"
    for p in pages:
        assert len(p.choices) == (1 if str(p.page_id) in {"Call", "Tape"} else 3)
        for c in p.choices:
            assert str(c.destination) in ids | {"None"}
    assert str(machine.get_editor_property("circuit")) == "Inspection"
    for name in ("A_LineMessage", "A_ShiftTape"):
        assert isinstance(assets.load_asset(DEST + "/Local/" + name), u.SoundWave)
    mesh = machine.get_editor_property("cabinet").get_editor_property("static_mesh")
    extent = mesh.get_bounds().box_extent
    u.log(f"Terminal half bounds {extent}")
    assert abs(extent.y - 39) < 1 and abs(extent.z - 88.5) < 1 and abs(extent.x - 25) < 1


def light_desk():
    # One soft task light for the steel frame. The screen itself is emissive.
    lamps = [a for a in editor.get_all_level_actors() if a.actor_has_tag("K03DeskLamp")]
    assert len(lamps) <= 1
    origin = u.Vector(26, 176, 224)
    aim = u.MathLibrary.find_look_at_rotation(origin, u.Vector(99, 196, 128))
    lamp = lamps[0] if lamps else editor.spawn_actor_from_class(u.SpotLight, origin, aim)
    lamp.modify()
    lamp.set_actor_label("K03 - Desk light")
    lamp.set_folder_path("Workshop/Inspection")
    props(lamp, tags=["K03DeskLamp", "WorkshopAccent"])
    light = lamp.light_component
    light.set_mobility(u.ComponentMobility.MOVABLE)
    props(light, use_inverse_squared_falloff=False, attenuation_radius=200.,
          light_falloff_exponent=1.8, inner_cone_angle=20., outer_cone_angle=43.,
          source_radius=5., volumetric_scattering_intensity=.12)
    light.set_cast_shadows(False)
    light.set_light_color(u.LinearColor(.72, .87, .92, 1.))
    light.set_intensity(1.7)


if art_only:
    # Refresh the exterior and station ID without rewriting the level, clips or page content.
    texture = assets.load_asset(DEST + "/T_TerminalCase") if verify else case_texture()
    program = assets.load_asset(DEST + "/DA_WorkshopLine")
    if not verify:
        props(program, header=HEADER)
        save(program)
    assert program.get_editor_property("header") == HEADER
    assert texture.get_editor_property("filter") == u.TextureFilter.TF_NEAREST
    assert texture.blueprint_get_size_x() == texture.blueprint_get_size_y() == 256
    u.log("TERMINAL ART READY")
elif audio_only:
    for clip in ("A_LineMessage", "A_ShiftTape"):
        assert isinstance(source(AUDIO / (clip + ".wav"), True), u.SoundWave)
    u.log("WORKSHOP TERMINAL AUDIO READY")
elif not verify:
    case = case_mesh()
    data = example()

if not audio_only and not art_only:
    assert levels.load_level(MAP)
    stations = [a for a in editor.get_all_level_actors()
                if isinstance(a, u.FactoryTerminal) and str(a.get_editor_property("circuit")) == "Inspection"]
    assert len(stations) <= 1
    if not verify:
        desk = stations[0] if stations else editor.spawn_actor_from_class(u.FactoryTerminal, u.Vector(91, 196, 145))
        desk.modify()
        desk.set_actor_label("K03 - Line terminal")
        desk.set_folder_path("Workshop/Inspection")
        props(desk, program=data, circuit="Inspection")
        desk.get_editor_property("cabinet").set_static_mesh(case)
        light_desk()
        check(desk)
        # Match BuildSandbox.py. Keep the authored bounds and runtime generation.
        # Saving the commandlet's empty default mesh disables the robot's routes.
        for actor in editor.get_all_level_actors():
            if isinstance(actor, u.RecastNavMesh) and actor.get_name() == "RecastNavMesh-Default":
                assert editor.destroy_actor(actor)
        assert levels.save_current_level()
    else:
        assert len(stations) == 1
        check(stations[0])
    u.log("WORKSHOP TERMINAL VERIFIED" if verify else "WORKSHOP TERMINAL BUILT")
