# Autumn birch

The 34 editable objects in `Birch.blend` share a ground-level origin. The octagonal trunk has a 56 cm foot and leans 12 cm towards +X by 8.6 m. The outer envelope matches the existing tree at 724.62 × 731.48 × 983.33 cm. Each of the 101 twig sprays has two folded wings to stay visible from oblique views. The export has 1,744 triangles and one material slot.

## Editing

Use Blender 5.3 with the material preview enabled. Keep the centre crease of each spray on its branch tip. From the repository root, export edited geometry in a background session.

```powershell
blender -b AssetKits/Birch/Birch.blend --python-exit-code 1 -P AssetKits/Birch/export.py
```

For private previews, open the blend in background mode with `-P AssetKits/Birch/review.py -- <existing-private-directory>`. Keep the renders outside the checkout.

The following procedural rebuild replaces the texture, editable blend and FBX. Save any manual changes first. Pillow draws twelve 128 px twig patterns beneath a continuous bark strip on a 512 × 512 sheet. Opaque foliage occupies 24.5–33.9% of each tile. Adjacent autumn colours pad the transparent texels to protect distant silhouettes.

```powershell
python -B AssetKits/Birch/atlas.py
blender -b --factory-startup --python-exit-code 1 -P AssetKits/Birch/model.py -P AssetKits/Birch/export.py
```

## Import and checks

Look for `BIRCH ATLAS READY` and `BIRCH FBX READY`. Export checks the original bounds, UVs, triangle area and a 1,900 triangle ceiling. In UE 5.9, run the project commandlet with `-run=pythonscript -script=<absolute path to Tools/BirchImport.py> -nullrhi -unattended -nop4`. Inputs stage into Saved/Birch to keep source references relative. Verify exit code 0 and `BIRCH IMPORT PASSED`.

The commandlet changes only `/Game/Arrival/Works/Birch` and the material and texture in `/Game/Kits/Birch`. Have the map owner assign `M_Birch` to slot 0 on existing tree components that override the mesh default. The older Arrival/Birch asset is separate. Leave transforms and collision settings intact.

Compare the same road, fence, sky and yard views in THALOS. Check that the trunk meets the ground, the sky shows between leaf clusters and branches stay readable when viewed from behind. Walk away and turn slowly to check cutout flicker and distant coverage. The material uses nearest filtering, two-sided masking and mip coverage preservation at the same 0.405 cutoff.
