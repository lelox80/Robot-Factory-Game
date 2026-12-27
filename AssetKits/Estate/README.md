# Gate 03 estate

A parked exterior prop with a dark red body, worn satin cladding, a mono wiper, wet smoked glass and a pressed alloy wheel face. The windows are opaque and the lamps have no dynamic lights. TH-071 retains the original registration. There are no branding assets.

## Edit and export

Open `Estate.blend` in Blender 5.3. All 21 objects use centimetres, share a vehicle origin and contribute to one static mesh. The hood faces +X. Keep the four wheel centres at X = −147 and 141 cm. The original model bounds run from (−227, −106, −4) to (221, 106, 157.5) cm. The actor has NoCollision. Keep the level's separate traversal shapes intact.

From the game root, export the edited scene with Blender in background mode. The export validates bounds, nondegenerate triangles, UV range and a 6,000 triangle ceiling. It joins the parts only in memory.

```powershell
blender -b AssetKits/Estate/Estate.blend --python-exit-code 1 -P AssetKits/Estate/export.py
```

For a complete procedural rebuild, the following command **replaces the blend file, both PNGs and the FBX**. Use it only after saving any manual edits separately.

```powershell
blender -b --factory-startup --python-exit-code 1 -P AssetKits/Estate/model.py -P AssetKits/Estate/export.py
```

`finish.py` generates a 4×4 sheet. Each 256 px cell has a four-pixel inset. UV coordinates start at the lower left. `T_Estate` is sRGB. `T_Estate_RME` stores roughness, metallic and reflector lift in linear RGB. For private Blender previews, append `-P AssetKits/Estate/review.py -- <existing-private-directory>` to a background invocation that opens the blend.

## Unreal

The commandlet stages fresh inputs from the kit under `ProductionContinues/Saved/Estate` to keep Unreal import metadata project-relative. Run the commandlet after cleaning Saved to refresh those inputs.

With the editor closed, run the UE 5.9 Python commandlet on the project using `-run=pythonscript -script=<absolute path to Tools/EstateImport.py> -unattended -nop4 -nullrhi`. Check the exit code and `ESTATE IMPORT PASSED`. The commandlet saves only the two textures and material under `/Game/Kits/Estate` and the existing `/Game/Arrival/Works/Car` mesh. The level owner must bind `/Game/Kits/Estate/M_Estate` to component slot 0 of `T03_Car` in THALOS to supersede its former paint override. Check the original car grip and pull-up tests and inspect both corners in the rain at player height.
