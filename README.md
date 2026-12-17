# Production Continues

A first-person factory prototype in Unreal Engine 5.9. The current level is `Workshop`. It includes a conveyor, a head inspection station, and lockers you can hide in.

## Run on Windows

Install Git LFS before cloning, then open `ProductionContinues/ProductionContinues.uproject` in Unreal Engine 5.9 and press Play. For standalone play, run `Pruefraum starten.cmd`. The launcher looks for the editor under `%USERPROFILE%\Epic Games\UE_5.9` and falls back to `UnrealEditor.exe` on PATH. The prototype uses Unreal's editor Python plugin for its gameplay logic.

- Use WASD to move and the mouse to look.
- Aim at the terminal buttons and left-click to classify a head.
- Look at a nearby locker and press E to hide. Press E again to exit.
- Press F1 to toggle the debug menu.

`Werkhalle.blend` contains the current hall geometry. Earlier Blender scenes and the robot concept images are included for reference.
