# THALOS One · Weathered kit

Use `kit_surface.py` from Blender to build industrial pieces for any level.
The module contains no level coordinates or actor names. The 26 existing
Gate 03 parts live in `Tools/LookModels.py`.

## Make a new part

Save this example as a Python file under `Tools` and run it in Blender.
It exports a single pump housing into a separate folder. Its pivot is at
ground level. The project uses centimetres and positive Z points up.

```python
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "AssetKits" / "Weathered"))
from kit_surface import MeshBuilder, Surface, export_fbx, preview_material

part = MeshBuilder(seed=92)
part.box(0, 0, 7, 152, 100, 14, Surface.CONCRETE)
part.box(0, 18, 87, 130, 48, 146, Surface.LIGHT_RIB)
part.pipe((0, -28, 14), (0, -28, 145), 12, Surface.STEEL, n=10)
part.pipe((0, -28, 145), (0, -28, 153), 16, Surface.OXIDE, n=10)
obj = part.finish("PumpHousing")
export_fbx(obj, root / "AssetKits" / "Pumps" / "PumpHousing.fbx")
obj.data.materials.append(preview_material())
```

Use one builder per independently seeded asset. Reuse a builder to continue
the same deterministic sequence after `finish()`. Boxes take centre and full
dimensions. Run vertical pipes from bottom to top, splitting at collars.
Pass panel corners in bottom-left, bottom-right, top-right, top-left order.
Chalk, steel and both ribbed finishes receive automatic trims on suitable
upright faces taller than 70 cm. Use `face(points, tile_id)` for a fixed label.
Reserve `continuous=True` for narrow single-island painted faces such as ivory.
Assign MI_Weathered_Outside or MI_Weathered_Inside in Unreal. Keep the raw UVs intact.

## Editing

Weathered.blend contains the editable meshes and a packed colour atlas. Placement
in the source scene is for inspection. Export each object in isolation with its
original pivot, in the same orientation as the supplied FBX. The Blender scripts
use the project's centimetre dimensions. The sliding gate is 356 cm wide and
travels 377 cm. Keep the unpowered call button dark. The powered indicator is a
separate level object.

Each UV tile has a 1.5% inset. T_Chalk holds sRGB base colour. T_Chalk_RMC
stores roughness, metallic and the visibility mask for the yellow conduit.
T_Chalk_N carries tangent-space normals. Tile 38 is reserved for the conduit.
Tile 15 is regular yellow paint, 33 is worn handrail paint, 22 is moss,
30 and 35 are oily concrete, 62 is oxide red and 63 is distressed ivory.
The first atlas tile is at the top left. All three textures use nearest sampling.
The level retains its full render resolution.

## Surface placement

The three 2048 × 1024 maps share a single UV scale of (0.5, 1) in Blender
and in the Unreal parent materials. UVs from 0 to 1 use the original tile
addresses. UVs from 1 to 2 select the trim bank and its matching paint.
This keeps the source texel density and one material slot per mesh.
Noise is sampled at every texel. No screen-space or texture block filter is used.

The separate T_EdgeTrim source maps measure 1024 × 512. They are packed into
the upper right of T_Chalk. From top to bottom the four strips are chalk,
steel, light ribbed siding and dark ribbed siding. Each extends across eight
tile widths. Sample the highest part of the strip at the upper edge of the
object. Vertical pipes use this cut directly below a collar. Avoid rotating
the trim, signage, cables or the ribbed sheet texture. The lower right
holds 32 variations of panel finishes. MeshBuilder picks a deterministic crop
and quarter turn per isotropic panel. Rotations are baked at export time.
Per-placement row changes belong to the Unreal material.

## Verify the kit

From the project root, run the following command. It builds an independent
pump station, checks seed variation, compares all 26 FBXs in a temporary
directory, validates trim direction and checks the original files' hashes.

```powershell
blender --background --factory-startup --python-exit-code 1 --python Tools/LookReuseCheck.py
```

To inspect fresh exports separately, pass `-- --output PATH` after
`--python Tools/LookModels.py`. Omitting the output path replaces the
kit's FBXs and Blender scene. `Tools/LookSurfaces.py` regenerates textures
using NumPy, Pillow and Windows Bahnschrift. To apply the sources
in UE 5.9, run Tools/LookMeshImport.py via the Unreal Python commandlet against
the copy. It checks mesh bounds and calls Tools/LookImport.py for the textures
and UV scale. The existing ambient tint and cable mask connections remain.

Before reviewing, check the inscription from spawn, the call button and cable,
the moving gate, the staff door under a flashlight, the yellow service rail,
the press frame and the concrete under the belt. Confirm legibility and
motion in a rendered game session.

## Place modules in another level

Use `/Game/Kits/Weathered/MI_Weathered_Outside` or `MI_Weathered_Inside` on
slot 0 of any mesh built with the atlas layout above. Both use the same
`M_Weathered` master and the three atlas textures in the same folder.
The master has no level references. No actor labels, world markers or
level scripts are needed to place static parts. For another project use
Unreal's Migrate command to carry the materials and texture dependencies.
Select the desired meshes separately. Their pivots and collision remain
the responsibility of the part author.

- Static parts default to automatic variation. UV0 is adjusted in the vertex
  shader before the shared texture reads. A coarse position key and an
  instance random value choose one of four paint rows. The cell size is 25 cm. Adjacent copies can
  share a row. A placement at the same pivot keeps its choice across reloads
  for ordinary static meshes. Change **Custom Primitive Data** float **2**
  to **1–4** to pin a specific row offset. Set it to **0** for automatic.
- Pin moving components before animating them. Otherwise the automatic
  selection can change when crossing a grid cell. For batch setup use
  `kit_material.prepare_mobility(actors, ['/Game/Kits/Weathered/M_Weathered'])`
  once in the editor, then save the level. It selects fixed offsets for
  movable parts and leaves static overrides alone. This kit reserves float
  index 2. Check for conflicts when combining it with another kit.
- Runoff follows the mesh's local vertical direction. Move, duplicate and
  turn upright parts around Z freely. For tipped or inverted assemblies
  generate the surface in its final upright frame so streaks drain down.
  Use the intended physical dimensions when generating new parts. Large
  scale changes affect texel density. Arbitrary legacy UVs need conversion.
- When editing the master graphs run `Tools/PanelVariations.py` in the
  isolated trial to refresh the shared shader code. The optional
  `-MigrateRain` switch resets the trial's earlier static overrides and
  pins the movable ones. It is only for migration of that existing test map.
- `Tools/WeatheredBench.py` rebuilds the disposable test map
  `/Game/PrivateTests/WeatheredBench` from a blank level. Nine placements
  share a material. The check moves modules, tests yaw and a changed layout,
  pins a moving part, saves, reloads and verifies material assignments.
  The scene sits outside the Windows map list and always-cook folders.


## Extending the surface set

The independent kit_oxide.py module generates periodic rust across both axes.
It combines irregular coverage, iron-stained paint and deeper pinholes at
the native tile resolution. The seed belongs to the material variant and
stays fixed during play. Changing the density offset in LookSurfaces.py
changes exposure without making each patch grow uniformly. Use the wet mask
only on trims so that quarter turns of the base paint stay convincing.

The placement shader can reflect smooth chalk and steel trims horizontally.
Their normal map now keeps X neutral, with fine relief carried by roughness
and the vertical profile. Ribbed edges retain both normal components.

## Mixed corrosion on repeated assemblies

This kit preserves the fine grain from the previous study. Of four samples
for each metal or paint finish, one stays entirely fine. Other samples
combine the same pores with isolated pockets of exposed iron. The boundaries
follow several overlapping shapes and the underlying grain. Trim drainage,
the original signs and the cable visibility mask have their existing slots.

There are two controls on visible repeats.

1. MeshBuilder keeps a small history for each subdivided panel. It excludes
   the previous two horizontal cells and the cell immediately below when
   choosing a paint sample. The separate random stream used for conflicts
   preserves all mesh dimensions and earlier UV crops. The rule applies
   inside that panel, not across the whole world.
2. The vertex shader reorders the four rows per finish using the position
   of a static placement. Pair exchanges followed by a row shift are
   one-to-one. Distinct neighbouring samples therefore stay distinct.
   Moving components with fixed offsets skip the positional exchanges.
   This adds vertex arithmetic with no extra texture reads or CPU updates.
   The same combination can recur on separated modules.

Rebuild the atlas with `python Tools/LookSurfaces.py`. When changing the UV
policy, rebuild the kit using Blender on `Tools/LookModels.py`, followed by
`Tools/LookReuseCheck.py` and `Tools/ComparePlacement.py`. The latter needs
a previous checkout in THALOS_ART_BASE to compare all 26 meshes and writes ChangedUV.txt. Set the same variable for CheckCorrosion.py.
Run `python Tools/CheckCorrosion.py` and `python Tools/CheckPlacement.py`
for texture and row-selection regressions. Use the Unreal Python commandlet
on `Tools/RefreshRust.py` with `-TexturesOnly` to update the three atlases and
six material graphs. Run `Tools/UpdateMix.py` with `-TexturesOnly -ChangedUV
-TestSeries` to reimport only meshes with new UVs and build the private
nine-module review row. Open `/Game/PrivateTests/WeatheredSeries` in the
editor to inspect the repeated placements. This review map is separate
from gameplay and sits outside the Windows cook list.
