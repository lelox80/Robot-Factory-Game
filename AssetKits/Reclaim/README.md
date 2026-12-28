# Reclaim · evacuation yard

Nine tile, mask and stencil materials for Factory Opening. The existing Gate 03 and Service Access assets remain independent. Units in the level generator are metres, with positive X pointing into the works.

## Source and import

Run `python -B AssetKits/Reclaim/bake.py` from the game root with NumPy and Pillow. The stencil uses the Windows Impact face. The metal surfaces share the existing Weathered kit's corrosion model. RGB channels pass through JPEG at quality 84 with 4:4:4 sampling, then the original hard cutouts are restored and the results stored as PNGs.

Run the Unreal 5.9 Python commandlet on `Tools/ImportReclaim.py` with `-AllowCommandletRendering -dx11 -RenderOffscreen` for the first import. Check for `RECLAIM IMPORT PASSED`. Run again with `-VerifyReclaim -nullrhi` to validate the saved material graphs and textures without writing assets. Expect `RECLAIM VERIFY PASSED`. Authored packages are under `/Game/Kits/Reclaim/`. This commandlet never edits a level.

## Placement

- `M_Patina`, `M_Drab` and `M_Scale` cover railings, army equipment and the broken edges of steel panels. Their use on the escape ladder and railings is a local component override.
- `M_Army` fits a two-to-one panel using the Gate enamel orientation.
- `M_Weed`, `M_Sedge`, `M_Ivy` and `M_Glass` use the vertical card helper. The image is rotated a quarter turn clockwise for the engine plane's local U axis to rise along Z at 90 degrees pitch. The `M_Moss` cutout works horizontally or vertically. All five cutouts are masked, two-sided and instanced.
- `Tools/OpeningFront.py` creates the wall opening and calls `Tools/OpeningReclaim.py` after the service wing. The latter file contains modular panel folds, rain troughs, planting, transport trestle, stretcher, equipment cases and helmets.
- The three `Runoff` markers are at the outlets over concrete. Surface height is 0.022 m. The mouths have no collision. Keep vines clear of moving parts, the throw arc and the door panel.

To preview the assembled kit, use the Factory Opening map workflow in [Factory Opening](../../Docs/FactoryOpening.md). Back up hand edits before reauthoring.
