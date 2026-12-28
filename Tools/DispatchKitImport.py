"""UE 5.9 Python commandlet. Imports only /Game/Kits/Dispatch.

AssetKits/Dispatch contains ready FBX and texture sources. To regenerate,
run DispatchKitTiles.py in Python 3, then DispatchKitBuild.py in Blender.
Pass -VerifyDispatch to inspect saved results without changing any assets.
"""
import json
from pathlib import Path
from shutil import copyfile
import unreal as u

root = Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == root
src = root / 'AssetKits/Dispatch'
dest = '/Game/Kits/Dispatch'
verify = '-verifydispatch' in u.SystemLibrary.get_command_line().lower()
stage = root / 'ProductionContinues/Saved/Dispatch'
if not verify:
    stage.mkdir(exist_ok=True, parents=True)
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
mp = u.MaterialProperty
parts = json.loads((src/'Dispatch.json').read_text(encoding='utf8'))
assert len(parts) == 13


def props(obj, **settings):
    for k, v in settings.items():
        obj.set_editor_property(k, v)
    return obj


def ingest(key, suffix):
    file = src / (key+suffix)
    path = dest+'/'+key
    assert file.is_file(), file
    if not verify:
        # Stage below the UE project to keep host-specific paths out of assets.
        local = stage/file.name
        copyfile(file, local)
        task = props(u.AssetImportTask(), filename=str(local), destination_path=dest,
                     destination_name=key, automated=True, save=False,
                     replace_existing=True, replace_existing_settings=True)
        if suffix == '.png':
            task.factory = u.TextureFactory()
        else:
            opt = props(u.FbxImportUI(), automated_import_should_detect_type=False,
                        mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_mesh=True,
                        import_as_skeletal=False, import_materials=False, import_textures=False)
            props(opt.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False,
                  generate_lightmap_u_vs=False)
            task.options = opt
        tools.import_asset_tasks([task])
        assert any(str(x).split('.')[0] == path for x in task.imported_object_paths), path
    obj = assets.load_asset(path)
    assert obj, path
    return obj


def material(name):
    path = dest+'/'+name
    m = assets.load_asset(path) if assets.does_asset_exist(path) else (
        None if verify else tools.create_asset(name, dest, u.Material, u.MaterialFactoryNew()))
    assert isinstance(m, u.Material), path
    if not verify:
        m.modify()
        lib.delete_all_material_expressions(m)
        lib.set_base_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, True)
    return m


def node(mat, kind, y, **keys):
    return props(lib.create_material_expression(mat, getattr(u, 'MaterialExpression'+kind), -450, y), **keys)


def tile(name):
    m = material('M_'+name)
    tex = {}
    tc, st = u.TextureCompressionSettings, u.MaterialSamplerType
    for suffix, compression, sampler, y in (
            ('', tc.TC_DEFAULT, st.SAMPLERTYPE_COLOR, -350),
            ('_RM', tc.TC_MASKS, st.SAMPLERTYPE_MASKS, 0),
            ('_N', tc.TC_NORMALMAP, st.SAMPLERTYPE_NORMAL, 350)):
        obj = ingest('T_'+name+suffix, '.png')
        settings = dict(compression_settings=compression, srgb=not suffix, filter=u.TextureFilter.TF_NEAREST)
        if not verify:
            props(obj, **settings)
            assert assets.save_loaded_asset(obj, False)
            tex[suffix] = node(m, 'TextureSample', y, texture=obj, sampler_type=sampler)
        assert all(obj.get_editor_property(k) == v for k, v in settings.items()), name
        assert (obj.blueprint_get_size_x(), obj.blueprint_get_size_y()) == (512, 512)
    for key, pin, channel in [('', mp.MP_BASE_COLOR, 'RGB'), ('_N', mp.MP_NORMAL, 'RGB'),
                              ('_RM', mp.MP_ROUGHNESS, 'R'), ('_RM', mp.MP_METALLIC, 'G')]:
        if not verify:
            assert lib.connect_material_property(tex[key], channel, pin), name
        assert lib.get_material_property_input_node(m, pin), name
    if not verify:
        assert assets.save_loaded_asset(m, False), name
    return m


tiles = {name: tile(name) for name in ('Floor', 'Wall', 'Steel')}
paint = assets.load_asset('/Game/Kits/Storm/MI_Storm_Yard')
assert paint
lamp = material('M_Tube')
if not verify:
    props(lamp, shading_model=u.MaterialShadingModel.MSM_UNLIT)
    colour = node(lamp, 'Constant3Vector', 0, constant=u.LinearColor(3.2, 4.1, 3.65, 1))
    assert lib.connect_material_property(colour, '', mp.MP_EMISSIVE_COLOR)
    assert assets.save_loaded_asset(lamp, False)
assert lib.get_material_property_input_node(lamp, mp.MP_EMISSIVE_COLOR)

for name, meta in parts.items():
    mesh = ingest(name, '.fbx')
    bounds = mesh.get_bounds()
    values = [getattr(vec, k) for vec in (bounds.origin, bounds.box_extent) for k in 'xyz']
    expected = meta['center']+[dim/2 for dim in meta['size']]
    assert max(abs(a-b) for a, b in zip(values, expected)) < .1, (name, values, expected)
    boxes = mesh.get_editor_property('body_setup').get_editor_property('agg_geom').get_editor_property('box_elems')
    assert len(boxes) == 1, (name, len(boxes))
    slots = mesh.get_editor_property('static_materials')
    assert len(slots) == (2 if name == 'StripLight' else 1), name
    tube = next((i for i, s in enumerate(slots)
                 if 'tube' in str(s.get_editor_property('material_slot_name')).lower()), 1)
    for index in range(len(slots)):
        mat = lamp if name == 'StripLight' and index == tube else tiles.get(meta['tile'], paint)
        if not verify:
            mesh.set_material(index, mat)
        assert mesh.get_material(index) == mat, name
    if not verify:
        assert assets.save_loaded_asset(mesh, False), name
    u.log('DISPATCH '+name+' '+str(meta['size'])+' cm')
u.log('DISPATCH KIT PASSED 13 modules, 13 hulls, 3 tiled finishes, 1 emissive tube material')
