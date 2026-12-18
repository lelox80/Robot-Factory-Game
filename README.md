# Production Continues

A first-person factory prototype in Unreal Engine 5.9. The current level is `Workshop`. It includes a conveyor, a head inspection station, and lockers you can hide in.

## Run on Windows

Install Git LFS before cloning, then open `ProductionContinues/ProductionContinues.uproject` in Unreal Engine 5.9 and press Play. For standalone play, run `Pruefraum starten.cmd`. The launcher looks for the editor under `%USERPROFILE%\Epic Games\UE_5.9` and falls back to `UnrealEditor.exe` on PATH. The prototype uses Unreal's editor Python plugin for its gameplay logic.

- Use WASD to move and the mouse to look.
- Aim at the terminal buttons and left-click to classify a head.
- Look at a nearby locker and press E to hide. Press E again to exit.
- Press F1 to toggle the debug menu.

`Werkhalle.blend` contains the current hall geometry. Earlier Blender scenes and the robot concept images are included for reference.

## Type A encounter

From spawn, turn left to face the red lights above door 03. Stay at least 1.45 m away. The encounter starts after two seconds when the door is in view. F2 replays it immediately. The player retains camera control throughout.

Roboter/A_Tuer_Mixamo.blend contains the full sequence with editable door shape keys and embedded sound. A_Mixamo.blend contains the isolated rig with five retargeted clips in the Action Editor. A_Breach.blend and A_Tuer.blend retain the first animation pass. A_Mixamo.fbx is the unrigged upload mesh. The game uses 24 fps transforms in Content/Python/actuator.json applied to the separate mechanical parts in Content/Breach. The sequence uses mirrored Hook Punch strikes with constrained wrist positions and a shortened Standard Walk stride. The chase uses Zombie Running. Running and Zombie Crawl remain separate Blender actions.

Impact frames are 24, 49, 66 and 100. The latch releases at 111. Walking spans 120–216 with 186 cm of travel. At frame 216 the robot starts looking for the player.

Press F1 then 4 to leave the locker, face door 03 from spawn and restart the entire encounter. F2 replays from the current viewpoint.

## Pursuit

After crossing the threshold, Type A runs toward visible players with the Mixamo Zombie Running cycle. A visible player within 1.06 m triggers a brief close-up with a mechanical sound, then the death screen. Press R to retry from the hatch encounter. F1 then 5 toggles both the scare and death for the session. With this disabled the chase still runs. The 100-degree field of view and cover rectangles are defined in Content/Python/pursuit.py for the Workshop layout. Update those rectangles when moving the cabinets, bench, conveyor or hatch.

Press E at a locker. Entering clears the last known target. The robot cannot track the player during the transition or while hidden. While the player hides, Type A walks a patrol through the workshop, hallway and pump room at 0.74 m/s using Standard Walk. After exiting, the robot needs fresh line of sight. F2 and F1 then 4 reset the chase along with the hatch.


## Hallway and pump room

Look for the green light between the two locker banks or press F1 then 6 (ZUM FLUR) to face the passage. This shortcut preserves the encounter state. Use F1 then 4 to start the encounter, then F1 then 6 to stage a pursuit. For repeated tests use F1 then 5 to turn off death.

The 8 m hallway leads to a 9 m by 8 m pump room. Circle the twin pumps to break sight, then double back through the same hallway. The pumps block both player movement and robot vision.

F1 then 7 toggles the fisheye lens for the session. It starts enabled and also curves the camera-mounted menu.
