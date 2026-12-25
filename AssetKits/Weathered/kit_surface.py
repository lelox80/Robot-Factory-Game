"""Blender builders for modular industrial assets using the Weathered atlas.

Input coordinates use Unreal centimetres with Z up. Blender receives a Y flip
and reversed winding. A builder has its own UV random stream. No scene,
selection, global RNG or file is changed by importing this module.
"""
from enum import IntEnum
from math import ceil, cos, floor, pi, sin
from pathlib import Path
from random import Random

import bpy
from mathutils import Vector


class Surface(IntEnum):
    """Stable tile IDs. Plain integers are accepted for all 64 atlas tiles."""
    CHALK = 0
    STEEL = 1
    OLIVE = 2
    IRON = 3
    RED = 4
    HAZARD = 7
    LIGHT_RIB = 9
    GRATE = 11
    YELLOW = 15
    CONCRETE = 30
    HANDRAIL = 33
    DARK_RIB = 48
    OXIDE = 62
    IVORY = 63


# These describe the atlas itself. All part dimensions belong in the caller.
PAINT = (0, 1, 2, 3, 4, 9, 48, 62)
TRIM_ROW = {0: 0, 1: 1, 9: 2, 48: 3}
RIBBED = (9, 48)
TILE_CM = {7: 64, 8: 344, 9: 252, 11: 114, 12: 84, 41: 155, 42: 180,
           47: 120, 48: 252, 63: 250, 22: 55}
BOX_FACES = ((0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4),
             (3, 2, 6, 7), (2, 0, 4, 6), (1, 3, 7, 5))


def _tile_uv(col, row, u, v, bank=0):
    return ((col + .015 + .97*u)/8 + bank, (7 - row + .015 + .97*v)/8)


class MeshBuilder:
    """Append shapes in local space, then call finish() for one static mesh.

    The seed advances between finish calls for reproducible kit sequences.
    Use separate builders for parts that should be independent of build order.
    """
    def __init__(self, seed=0):
        self._rng = Random(seed)
        # Keep conflict resolution independent of crop, rotation and model RNG.
        self._neighbours = Random(str(seed) + '/neighbours')
        self.rows_replaced = 0
        self._vertices = []
        self._faces = []
        self._coords = []

    def face(self, points, surface, uv=None):
        """Fixed orientation for labels and details. None selects raw UVs."""
        if uv is None:
            uv = [(0, 0), (1, 0), (1, 1), (0, 1)][:len(points)]
        if len(points) < 3 or len(points) != len(uv):
            raise ValueError('Provide one UV pair per face corner')
        first = len(self._vertices)
        self._vertices.extend((x, -y, z) for x, y, z in points)
        self._faces.append(list(reversed(range(first, len(self._vertices)))))
        if surface is None:
            self._coords.extend(reversed(uv))
        else:
            self._coords.extend(_tile_uv(surface % 8, surface // 8, u, v)
                                for u, v in reversed(uv))

    def _panel_uv(self, surface, w, h):
        variant = surface in PAINT
        directional = surface in RIBBED
        if variant:
            col = PAINT.index(surface)
            row = 4 + self._rng.randrange(4)
            left = 0 if directional else self._rng.uniform(0, 1-w)
            low = self._rng.uniform(0, 1-h)
        else:
            col, row = surface % 8, surface // 8
            left, low = (1-w)*.5, (1-h)*.5
        corners = [(left, low), (left+w, low), (left+w, low+h), (left, low+h)]
        if (variant and not directional) or surface in (30, 35):
            for _ in range(self._rng.randrange(4)):
                corners = [(v, 1-u) for u, v in corners]
        return [_tile_uv(col, row, u, v, int(variant)) for u, v in corners]

    def _top_trim(self, a, b, c, d, width, surface):
        """Cut once at a real upper edge, never at every repeating paint tile."""
        portion = min(.56, 132/(d.z-a.z))
        p, q = d.lerp(a, portion), c.lerp(b, portion)
        strips = max(1, ceil(width/6))
        span = width/strips
        start = self._rng.uniform(.02, 7.98-span)
        if surface in RIBBED:
            start = floor(start*128/12)*12/128 + .015
        for k in range(strips):
            u, v = 1 + start/8, 1 - (TRIM_ROW[surface] + .025)/8
            du, dv = span/8, .95/8
            f, g = k/strips, (k+1)/strips
            self.face([p.lerp(q, f), p.lerp(q, g), d.lerp(c, g), d.lerp(c, f)],
                      None, [(u, v-dv), (u+du, v-dv), (u+du, v), (u, v)])
            start = self._rng.uniform(.02, 7.98-span)
        return p, q

    def panel(self, points, surface, continuous=False):
        """Quad from lower left to lower right, upper right, upper left.

        Set continuous for a narrow panel that needs a single tall UV island.
        Signage should use face() instead to avoid any automatic subdivision.
        """
        a, b, c, d = map(Vector, points)
        unit = TILE_CM.get(surface, 175)
        width, height = (b-a).length/unit, (d-a).length/unit
        if continuous and height > 1 and width <= 1:
            height = 1.
        if (surface in TRIM_ROW and d.z-a.z > 70 and abs(b.z-a.z) < .1
                and width > .051):
            d, c = self._top_trim(a, b, c, d, width, surface)
            height = (d-a).length/unit
        nx, ny = max(1, ceil(width)), max(1, ceil(height))
        w, h = width/nx, height/ny

        def point(i, j):
            return a.lerp(b, i/nx).lerp(d.lerp(c, i/nx), j/ny)

        chosen = {}
        for j in range(ny):
            for i in range(nx):
                tile = self._rng.choice([30, 35]) if surface == 30 else surface
                uv = self._panel_uv(tile, w, h)
                if tile in PAINT:
                    row = int(uv[0][1] * 8)
                    # Reject the previous two horizontal cells and the one
                    # directly below. A permutation in Unreal preserves this.
                    avoid = {chosen.get(pos) for pos in ((i-1,j),(i-2,j),(i,j-1))}
                    if row in avoid:
                        alternate = self._neighbours.choice([r for r in range(4) if r not in avoid])
                        uv = [(u, v + (alternate-row)/8) for u, v in uv]
                        row = alternate
                        self.rows_replaced += 1
                    assert row not in avoid and all(int(v*8)==row for u,v in uv)
                    chosen[i,j]=row
                self.face([point(i, j), point(i+1, j), point(i+1, j+1), point(i, j+1)],
                          None, uv)

    def box(self, x, y, z, width, depth, height, surface, continuous=False):
        """Box centred on (x, y, z), with full dimensions in centimetres."""
        points = [(x+i*width/2, y+j*depth/2, z+k*height/2)
                  for k in (-1, 1) for j in (-1, 1) for i in (-1, 1)]
        for indices in BOX_FACES:
            self.panel([points[i] for i in indices], surface, continuous)

    def pipe(self, a, b, radius, surface, n=8, r2=None):
        """Capped faceted pipe. Build upward for vertical runs below a collar."""
        a, b = Vector(a), Vector(b)
        if n < 3 or a == b or radius <= 0 or (r2 is not None and r2 <= 0):
            raise ValueError('A pipe needs distinct endpoints, positive radii and at least three sides')
        axis = (b-a).normalized()
        u = axis.orthogonal().normalized()
        v = axis.cross(u)
        rings = [[p + rad*(cos(2*pi*i/n)*u + sin(2*pi*i/n)*v) for i in range(n)]
                 for p, rad in [(a, radius), (b, radius if r2 is None else r2)]]
        for i in range(n):
            j = (i+1) % n
            self.panel([rings[0][i], rings[0][j], rings[1][j], rings[1][i]], surface)
            for k, center in enumerate((a, b)):
                self.face([center, rings[k][i if k else j], rings[k][j if k else i]],
                          surface, [(.5, .5),
                                    (.5+.47*cos(i*2*pi/n), .5+.47*sin(i*2*pi/n)),
                                    (.5+.47*cos(j*2*pi/n), .5+.47*sin(j*2*pi/n))])

    def wire(self, points, radius, surface):
        for a, b in zip(points, points[1:]):
            self.pipe(a, b, radius, surface, 6)

    def finish(self, name, collection=None):
        """Link the object at the origin and clear only the geometry buffers."""
        if not self._vertices:
            raise ValueError('Build at least one face before finish()')
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self._vertices, [], self._faces)
        mesh.update()
        uv = mesh.uv_layers.new()
        for i, coord in enumerate(self._coords):
            uv.data[i].uv = coord
        obj = bpy.data.objects.new(name, mesh)
        (collection or bpy.context.collection).objects.link(obj)
        self._vertices.clear()
        self._faces.clear()
        self._coords.clear()
        return obj


def export_fbx(obj, path):
    """Export one object with the project axis and unit convention."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    view = bpy.context.view_layer
    active, selected = view.objects.active, list(bpy.context.selected_objects)
    try:
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        view.objects.active = obj
        result = bpy.ops.export_scene.fbx(
            filepath=str(path), use_selection=True, global_scale=.01,
            axis_forward='-Y', axis_up='Z', use_mesh_modifiers=False, mesh_smooth_type='FACE')
        if 'FINISHED' not in result:
            raise RuntimeError(f'Could not export {path}')
    finally:
        obj.select_set(False)
        for previous in selected:
            previous.select_set(True)
        view.objects.active = active


def preview_material(atlas=None):
    """Blender base-colour preview using the same atlas scale as Unreal."""
    path = Path(atlas) if atlas else Path(__file__).with_name('T_Chalk.png')
    img = bpy.data.images.load(str(path), check_existing=True)
    if not img.packed_file:
        img.pack()
    mat = bpy.data.materials.new(name='Chalk and oxide')
    if not mat.use_nodes:
        mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    tex = nodes.new('ShaderNodeTexImage')
    tex.image, tex.interpolation, tex.location = img, 'Closest', (-370, 286)
    mapping = nodes.new('ShaderNodeVectorMath')
    mapping.operation = 'MULTIPLY'
    mapping.inputs[1].default_value = (.5, 1, 1)
    mapping.location = (-610, 286)
    uvs = nodes.new('ShaderNodeTexCoord')
    uvs.location = (-860, 286)
    links.new(uvs.outputs['UV'], mapping.inputs[0])
    links.new(mapping.outputs[0], tex.inputs['Vector'])
    links.new(tex.outputs['Color'], nodes.get('Principled BSDF').inputs['Base Color'])
    return mat
