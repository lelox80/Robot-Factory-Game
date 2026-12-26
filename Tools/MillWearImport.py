"""UE 5.9 -run=pythonscript -script=<path to this file> after MillWearExport.py.
Import only the Builder variants. Verify the originals' bounds, origins and box collision.
"""
from pathlib import Path
import unreal as u

project = Path(__file__).resolve().parents[1] / "ProductionContinues"
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() == project
source = project / "Saved/MillWear"
destination = "/Game/Kits/MillWear"
assets = u.EditorAssetLibrary
material = assets.load_asset("/Game/Kits/Weathered/MI_Weathered_Inside")
assert material


def props(obj, **settings):
    for key, value in settings.items():
        obj.set_editor_property(key, value)
    return obj


def bounds(mesh):
    box = mesh.get_bounds()
    return [getattr(p, k) for p in (box.origin, box.box_extent) for k in "xyz"]


checked = []
for name in (source / "parts.txt").read_text(encoding="utf-8").split():
    original = assets.load_asset("/Game/Kits/Architecture01/" + ("Wall" if name.endswith("Wall") else name))
    target = "MW_" + name
    path = destination + "/" + target
    options = props(u.FbxImportUI(), automated_import_should_detect_type=False,
                    mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH, import_mesh=True,
                    import_materials=False, import_textures=False, import_as_skeletal=False)
    props(options.static_mesh_import_data, combine_meshes=True, auto_generate_collision=False,
          generate_lightmap_u_vs=False)
    task = props(u.AssetImportTask(), filename=str(source / (target + ".fbx")),
                 destination_path=destination, destination_name=target, automated=True,
                 save=False, replace_existing=True, replace_existing_settings=True, options=options)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    assert any(str(p).split(".")[0] == path for p in task.get_editor_property("imported_object_paths")), path
    mesh = assets.load_asset(path)
    assert max(abs(a - b) for a, b in zip(bounds(original), bounds(mesh))) < .05, name
    assert len(mesh.get_editor_property("static_materials")) == 1, name
    boxes = mesh.get_editor_property("body_setup").get_editor_property("agg_geom").get_editor_property("box_elems")
    assert len(boxes) == 1, name
    mesh.set_material(0, material)
    assert mesh.get_material(0) == material, name
    checked.append(mesh)

for mesh in checked:
    assert assets.save_loaded_asset(mesh, False), mesh
u.log(f"MILL WEAR PASSED {len(checked)} meshes with matching bounds, one box and weathered material")
