"""blender -b AssetKits/Architecture01.blend --python-exit-code 1 -P Tools/MillWearExport.py

Bake Builder-only UVs from the existing kit faces. The source scene is never saved.
Run MillWearImport.py in the Unreal Python commandlet afterwards.
Append -- UpperWall LowerWall to export and import only the two plain finishes.
"""
from pathlib import Path
import sys

import bpy

root = Path(__file__).resolve().parents[1]
assert Path(bpy.data.filepath).resolve() == root / "AssetKits/Architecture01.blend"
assert abs(bpy.context.scene.unit_settings.scale_length - .01) < .00001
sys.path.insert(0, str(root / "AssetKits/Weathered"))
from kit_surface import MeshBuilder, Surface as S

out = root / "ProductionContinues/Saved/MillWear"
out.mkdir(parents=True, exist_ok=True)
parts = "Wall Floor Beam Frame Column Rail Step Deck Panel Machine Tank Crate UpperWall LowerWall".split()
selected = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else parts
assert selected and set(selected) <= set(parts)


def finish(name, col, row):
    # Architecture01's 128 px swatches, indexed from Blender's lower left.
    if name == "Floor":
        return S.CONCRETE
    if name == "Panel":
        return S.OLIVE
    if row == 3:
        return (S.IRON, S.IRON, S.STEEL, S.OLIVE, S.IRON, S.STEEL, S.CHALK, S.HANDRAIL)[col]
    if row == 2:
        return (S.OXIDE, S.RED, S.IVORY, S.OLIVE, S.OXIDE, S.STEEL, S.IRON, S.OLIVE)[col]
    if name == "Deck" or name == "Step":
        return S.GRATE
    if name == "Crate":
        return S.OXIDE
    if row == 4:
        return S.HAZARD
    return 12 if col == 2 else S.HANDRAIL  # machine vents and caution paint


def rewrap(source, name, seed):
    builder = MeshBuilder(seed)
    mesh = source.data
    uv = mesh.uv_layers.active.data
    for face in mesh.polygons:
        # MeshBuilder uses Unreal centimetres, with reversed winding and Y.
        points = [mesh.vertices[i].co.copy() for i in reversed(face.vertices)]
        for p in points:
            p.y *= -1
        col, row = (int(8 * sum(uv[i].uv[k] for i in face.loop_indices) / len(points))
                    for k in (0, 1))
        paint = finish(source.name, col, row)
        if len(points) != 4:
            # Keep cylindrical end caps as one island inside the original paint tile.
            coords = [tuple((8 * v) % 1 for v in uv[i].uv) for i in reversed(face.loop_indices)]
            builder.face(points, paint, coords)
            continue
        # Runoff starts at the real top edge of each upright panel.
        start = min(range(4), key=lambda i: points[i].z + points[(i+1) % 4].z)
        a, b, c, d = points[start:] + points[:start]
        if name in ("UpperWall", "LowerWall") and (row >= 5 or paint == S.IRON):
            # Paint over the dark kicker as well, so stacked panels have no false skirting.
            builder.panel([a, b, c, d], S.CHALK if name == "UpperWall" else S.OLIVE)
        elif name == "Wall" and row >= 5:
            p, q = a.lerp(d, .30), b.lerp(c, .30)
            builder.panel([a, b, q, p], S.OLIVE)
            builder.panel([p, q, c, d], S.CHALK)
        else:
            builder.panel([a, b, c, d], paint)
    return builder.finish("MW_" + name)


for name in selected:
    source = bpy.data.objects["Wall" if name.endswith("Wall") else name]
    obj = rewrap(source, name, 297 + parts.index(name))
    assert max(abs(a - b) for a, b in zip(source.dimensions, obj.dimensions)) < .05, name
    assert abs(sum(f.area for f in obj.data.polygons) - sum(f.area for f in source.data.polygons)) < 1., name
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, 0))
    box = bpy.context.object
    box.name = box.data.name = "UBX_" + obj.name + "_00"
    box.dimensions = source.dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    result = bpy.ops.export_scene.fbx(
        filepath=str(out / (obj.name + ".fbx")), use_selection=True, object_types={"MESH"},
        axis_forward="-Y", axis_up="Z", apply_unit_scale=True, mesh_smooth_type="FACE",
        bake_anim=False, path_mode="STRIP")
    assert "FINISHED" in result, name
    print("MillWear", name, len(obj.data.polygons), "faces")
(out / "parts.txt").write_text(" ".join(selected), encoding="utf-8")
