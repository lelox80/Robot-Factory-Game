"""UE 5.9 commandlet for the reusable, full-UV Wayfinding plates. No level writes.

Use -VerifyWayfinding for a read-only check after opening a fresh editor process.
"""
from pathlib import Path
from shutil import copyfile
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
PROJECT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert PROJECT == ROOT / 'ProductionContinues'
SOURCE = ROOT / 'AssetKits' / 'Wayfinding'
STAGE = PROJECT / 'Saved' / 'Wayfinding'
KIT = '/Game/Kits/Wayfinding'
NAMES = ('Gate', 'Roof', 'Dispatch', 'Transfer', 'Release', 'HighBay', 'Note', 'Line')
COMMAND = u.SystemLibrary.get_command_line().lower()
VERIFY = '-verifywayfinding' in COMMAND
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary


def props(obj, **fields):
    for key, value in fields.items():
        obj.set_editor_property(key, value)
    return obj


def import_face(key):
    # Keep Unreal import metadata project-relative on every workstation.
    STAGE.mkdir(exist_ok=True, parents=True)
    file = STAGE / (key + '.png')
    copyfile(SOURCE / file.name, file)
    task = props(u.AssetImportTask(), filename=str(file), destination_path=KIT,
                 destination_name=key, automated=True, save=False,
                 replace_existing=True, replace_existing_settings=True)
    task.factory = u.TextureFactory()
    tools.import_asset_tasks([task])
    paths = task.get_editor_property('imported_object_paths')
    assert any(str(item).split('.')[0] == KIT + '/' + key for item in paths), (key, paths)
    texture = assets.load_asset(KIT + '/' + key)
    assert texture
    props(texture, srgb=True, filter=u.TextureFilter.TF_NEAREST,
          compression_settings=u.TextureCompressionSettings.TC_DEFAULT,
          address_x=u.TextureAddress.TA_CLAMP, address_y=u.TextureAddress.TA_CLAMP)
    assert assets.save_loaded_asset(texture, False)
    return texture


def surface(key, texture, ambient, roughness):
    path = KIT + '/' + key
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        key, KIT, u.Material, u.MaterialFactoryNew())
    assert isinstance(mat, u.Material), path
    mat.modify()
    lib.delete_all_material_expressions(mat)
    props(mat, two_sided=False, blend_mode=u.BlendMode.BLEND_OPAQUE)

    def node(kind, x, y, **fields):
        cls = getattr(u, 'MaterialExpression' + kind)
        return props(lib.create_material_expression(mat, cls, x, y), **fields)

    # A single colour sample drives both the lit paint and the yard's low ambient lift.
    face = node('TextureSample', -710, -80, texture=texture)
    lift = node('ScalarParameter', -715, 310, parameter_name='Ambient tint', default_value=ambient)
    fill = node('Multiply', -290, 230)
    rough = node('Constant', -275, 30, r=roughness)
    assert lib.connect_material_expressions(face, 'RGB', fill, 'A')
    assert lib.connect_material_expressions(lift, '', fill, 'B')
    assert lib.connect_material_property(face, 'RGB', u.MaterialProperty.MP_BASE_COLOR)
    assert lib.connect_material_property(rough, '', u.MaterialProperty.MP_ROUGHNESS)
    assert lib.connect_material_property(fill, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    if '-nullrhi' not in COMMAND:
        errors = lib.recompile_material(mat)
        assert not errors, errors
    assert assets.save_loaded_asset(mat, False)
    return mat


if not VERIFY:
    for name in NAMES:
        assert (SOURCE / ('T_' + name + '.png')).is_file(), name

for name in NAMES:
    tex_name, mat_name = 'T_' + name, 'M_' + name
    size = 512 if name == 'Note' else 256
    ambient = {'Release': .12, 'Note': .095}.get(name, .062)
    roughness = .91 if name == 'Note' else .58
    if VERIFY:
        tex = assets.load_asset(KIT + '/' + tex_name)
        material = assets.load_asset(KIT + '/' + mat_name)
    else:
        tex = import_face(tex_name)
        material = surface(mat_name, tex, ambient, roughness)
    assert tex and isinstance(material, u.Material), name
    assert (tex.blueprint_get_size_x(), tex.blueprint_get_size_y()) == (size, size//2), name
    assert tex.get_editor_property('filter') == u.TextureFilter.TF_NEAREST
    assert tex.get_editor_property('srgb')
    assert material.get_editor_property('blend_mode') == u.BlendMode.BLEND_OPAQUE
    assert not material.get_editor_property('two_sided')
    u.log('WAYFINDING READY ' + KIT + '/' + mat_name)
u.log('WAYFINDING VERIFY PASSED' if VERIFY else 'WAYFINDING IMPORT PASSED')
