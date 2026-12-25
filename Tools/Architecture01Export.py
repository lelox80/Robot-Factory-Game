"""Blender 5.3, from the game root:
blender -b AssetKits/Architecture01.blend --python-exit-code 1 -P Tools/Architecture01Export.py
Optionally append -- Wall Floor to export only those named parts.
Edit the individual mesh in Edit Mode. Keep local origins centered and unit scale.
The layout offsets in the .blend are for browsing the parts, not for export.
"""

from pathlib import Path
import json
import sys

import bpy
from mathutils import Matrix

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ProductionContinues" / "Saved" / "Architecture01"
KIT = "Architecture01"


def collision(name, size):
    """Simple collision boxes as local center (cm) and size. Keep both openings clear."""
    if name == "Gate":
        return [
            ((-180, 0, 0), (40, 20, 400)),
            ((180, 0, 0), (40, 20, 400)),
            ((0, 0, 175), (320, 20, 50)),
        ]
    if name == "Window":
        return [
            ((-90, 0, 0), (20, 20, 300)),
            ((90, 0, 0), (20, 20, 300)),
            ((0, 0, -100), (160, 20, 100)),
            ((0, 0, 110), (160, 20, 80)),
        ]
    return [((0, 0, 0), size)]


def export_piece(obj):
    name = obj.name
    size = tuple(obj["size_cm"])
    assert obj.type == "MESH" and len(obj.material_slots) == 1, name
    assert obj.data.uv_layers.active and not obj.parent, name
    assert all(abs(n - 1) < .001 for n in obj.scale), name + " requires unit scale"
    for axis, extent in enumerate(size):
        lo = min(pt[axis] for pt in obj.bound_box)
        hi = max(pt[axis] for pt in obj.bound_box)
        assert abs(hi * 2 - extent) < .05 and abs(lo * 2 + extent) < .05, (name, axis, lo, hi, extent)
    # Construct collision meshes in memory only. Never write changes to the source file.
    original = obj.matrix_world.copy()
    boxes = []
    try:
        obj.matrix_world = Matrix.Identity(4)
        for i, (origin, dims) in enumerate(collision(name, size)):
            bpy.ops.mesh.primitive_cube_add(size=1, location=origin)
            box = bpy.context.object
            box.name = box.data.name = f"UBX_{name}_{i:02d}"
            box.dimensions = dims
            bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
            boxes.append(box)
        bpy.ops.object.select_all(action="DESELECT")
        for piece in [obj, *boxes]:
            piece.select_set(True)
        bpy.context.view_layer.objects.active = obj
        result = bpy.ops.export_scene.fbx(
            filepath=str(OUT / (name + ".fbx")),
            use_selection=True,
            object_types={"MESH"},
            axis_forward="-Y",
            axis_up="Z",
            apply_unit_scale=True,
            mesh_smooth_type="FACE",
            bake_anim=False,
            path_mode="STRIP",
        )
        assert "FINISHED" in result, name
    finally:
        obj.matrix_world = original
        for box in boxes:
            bpy.data.objects.remove(box, do_unlink=True)
    return {"size_cm": size, "collision_boxes": len(boxes)}


assert Path(bpy.data.filepath).resolve() == ROOT / "AssetKits" / (KIT + ".blend")
assert abs(bpy.context.scene.unit_settings.scale_length - .01) < .00001
OUT.mkdir(exist_ok=True, parents=True)
atlas = bpy.data.images["T_Architecture01.png"]
assert atlas.packed_file and not atlas.is_dirty, "Pack and save the atlas before exporting"
(OUT / atlas.name).write_bytes(atlas.packed_file.data)
parts = {o.name: o for o in bpy.context.scene.objects if o.get("kit_id") == KIT}
chosen = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
manifest = {name: export_piece(parts[name]) for name in sorted(chosen or parts)}
(OUT / "Architecture01.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
print("Architecture 01 exported", len(manifest), "meshes")
