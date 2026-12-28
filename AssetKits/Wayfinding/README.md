# THALOS One · Wayfinding

Use a separate 2:1 front face with a single UV island spanning the full square. U increases to the right, V down. Keep positive scale and point the face normal at the reader. A shallow steel backplate hides the unprinted side. For a double-sided sign, mount two faces facing away from each other.

Assign one material from `/Game/Kits/Wayfinding` per face. Each uses one sRGB texture, nearest filtering, clamp addressing, standard mipmaps and opaque shading. The enamel is rough enough to keep text readable under a grazing light. The low ambient contribution follows the printed colour. Use a scene light for the release control.

| Material | Purpose | Placement |
| --- | --- | --- |
| M_Gate | THALOS ONE / GATE 03 | Main entrance |
| M_Roof | ROOF ACCESS → | Approach with a right turn |
| M_Dispatch | DISPATCH / 04 | Dispatch entrance |
| M_Transfer | TRANSFER / S4 | S4 transfer route |
| M_Release | RELEASE ↓ | Directly above the lever |
| M_HighBay | LS8 / HIGH BAY | High bay threshold |
| M_Line | STAFF / S4 | Staff route |
| M_Note | S4 called for you. Go through Dispatch. | At reading height with room to approach |

The route code sits in a red end panel. Dark enamel marks large landmarks. Reserve safety yellow for the release control. To change direction, redraw the arrow in `bake.py` and create a new asset key. Mirroring the whole panel reverses its lettering.

## Rebuild

The supplied PNGs are ready for import. To recreate them, use Windows with Bahnschrift and Ink Free installed, Python, NumPy and Pillow. Use the original local fonts. No font files are distributed. The reference bake uses Pillow 11.1.0 and NumPy 1.26.4.

```powershell
python -B AssetKits/Wayfinding/bake.py
python -B AssetKits/Wayfinding/bake.py --check
```

The first command replaces the eight PNGs. The second checks their decoded pixels without writing. Use `--proof <external-path.png>` to save a review sheet outside the repository. The seven 256 × 128 enamel plates reuse the Weathered kit's corrosion field. The 512 × 256 paper note keeps the handwriting legible up close. Each colour texture passes through JPEG Q84 with 4:4:4 sampling once, then stores the decoded pixels in PNG. Always rebake from source to avoid accumulating compression.

## Unreal Engine 5.9

From the repository root with the editor closed, run the commandlet under the map owner's control. It stages PNGs under Saved/Wayfinding and creates or updates just the eight T_ textures and eight M_ materials. It does not open or save a level.

```powershell
$project = (Resolve-Path ProductionContinues/ProductionContinues.uproject).Path
$script = (Resolve-Path Tools/WayfindingImport.py).Path
UnrealEditor-Cmd.exe $project -run=pythonscript "-script=$script" -nullrhi -unattended -nop4
UnrealEditor-Cmd.exe $project -run=pythonscript "-script=$script" -nullrhi -unattended -nop4 -VerifyWayfinding
```

Check exit code 0 and `WAYFINDING IMPORT PASSED`, then `WAYFINDING VERIFY PASSED` for the read-only run. In a rendered build check the visible side, text direction, both arrows, contrast from the approach and the note at reading distance. The lever should be directly below the yellow arrow.
