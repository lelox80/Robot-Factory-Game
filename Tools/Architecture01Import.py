"""Import the last Architecture01Export.py selection into Unreal Editor 5.9.

Run via -run=pythonscript -script=<path to this file> with the editor closed.
Using the project's legacy FBX factory preserves UBX collision and one atlas
slot. The commandlet saves only the kit, never a map. Reimport replaces the
selected mesh assets in place and preserves their Unreal paths.
"""

import json
from pathlib import Path

import unreal as u

PROJECT = Path(__file__).resolve().parents[1] / "ProductionContinues"
SOURCE = PROJECT / "Saved" / "Architecture01"
DEST = "/Game/Kits/Architecture01"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
matlib = u.MaterialEditingLibrary


def props(obj, **values):
    for key, val in values.items():
        obj.set_editor_property(key, val)
    return obj


def import_file(name, extension):
    file = SOURCE / (name + extension)
    target = DEST + "/" + name
    task = props(u.AssetImportTask(), filename=str(file), destination_path=DEST,
                 destination_name=name, automated=True, save=False,
                 replace_existing=True, replace_existing_settings=True)
    if extension == ".fbx":
        opts = props(u.FbxImportUI(), automated_import_should_detect_type=False,
                     mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                     import_mesh=True, import_materials=False,
                     import_textures=False, import_as_skeletal=False)
        props(opts.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False,
              generate_lightmap_u_vs=False)
        task.options = opts
    elif extension == ".png":
        # The default Interchange factory stores a workstation-specific absolute path
        # in its node UID. TextureFactory keeps only project-relative source metadata.
        task.factory = u.TextureFactory()
    tools.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    assert paths and any(str(x).split(".")[0] == target for x in paths), (name, paths)
    imported = assets.load_asset(target)
    assert imported, target
    return imported


def material(texture):
    name = "M_Architecture01"
    path = DEST + "/" + name
    if assets.does_asset_exist(path):
        return assets.load_asset(path)
    m = tools.create_asset(name, DEST, u.Material, u.MaterialFactoryNew())
    texture_node = props(matlib.create_material_expression(m, u.MaterialExpressionTextureSample, -670, 0),
                         texture=texture)
    # A low base lift keeps interiors readable even with a subdued skylight.
    lift = props(matlib.create_material_expression(m, u.MaterialExpressionMultiply, -350, 240), const_b=.14)
    roughness = props(matlib.create_material_expression(m, u.MaterialExpressionConstant, -350, 470), r=.74)
    assert matlib.connect_material_expressions(texture_node, "RGB", lift, "A")
    assert matlib.connect_material_property(texture_node, "RGB", u.MaterialProperty.MP_BASE_COLOR)
    assert matlib.connect_material_property(lift, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert matlib.connect_material_property(roughness, "", u.MaterialProperty.MP_ROUGHNESS)
    # The editor compiles on first use. -nullrhi cannot compile materials.
    return m


assert PROJECT == Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
manifest = json.loads((SOURCE / "Architecture01.json").read_text(encoding="utf-8"))
assert manifest and all(name.isidentifier() and (SOURCE / (name + ".fbx")).is_file() for name in manifest)
atlas = import_file("T_Architecture01", ".png")
props(atlas, srgb=True, filter=u.TextureFilter.TF_NEAREST)
surface = material(atlas)
props(surface, used_with_instanced_static_meshes=True)
checked = [atlas, surface]
for key, spec in manifest.items():
    mesh = import_file(key, ".fbx")
    bounds = mesh.get_bounds()
    actual_size = [getattr(bounds.box_extent, k) * 2 for k in "xyz"]
    shapes = mesh.get_editor_property("body_setup").get_editor_property("agg_geom")
    collision_count = len(shapes.get_editor_property("box_elems"))
    u.log(f"Architecture 01 · {key} {actual_size}, center {bounds.origin}, shapes {collision_count}")
    assert max(abs(getattr(bounds.origin, k)) for k in "xyz") < .05, key
    assert max(abs(a - b) for a, b in zip(actual_size, spec["size_cm"])) < .1, key
    assert collision_count == spec["collision_boxes"], (key, collision_count)
    assert len(mesh.get_editor_property("static_materials")) == 1, key
    mesh.set_material(0, surface)
    checked.append(mesh)

for asset in checked:
    assert assets.save_loaded_asset(asset, False), asset.get_path_name()
u.log(f"ARCHITECTURE 01 PASSED · {len(manifest)} mesh bounds, pivots, collision shapes and material slots")
