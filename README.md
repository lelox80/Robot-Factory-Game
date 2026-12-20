# Production Continues

A first-person factory prototype in Unreal Engine 5.9. The main World Partition level is `THALOS`. The separate `Workshop` demo includes a conveyor, a head inspection station, and lockers you can hide in.

## Run on Windows

Install Git LFS before cloning. Use Unreal Engine 5.9, Visual Studio 2022 with MSVC 14.44 and the Windows SDK. From the repository root in PowerShell, build the editor module once and after C++ changes.

```powershell
$engine = "$env:USERPROFILE\Epic Games\UE_5.9\Engine"
$project = (Resolve-Path .\ProductionContinues\ProductionContinues.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" ProductionContinuesEditor Win64 Development "-Project=$project"
```

On the original workstation, the compatible MSVC 14.44 toolchain is installed separately. Set `$env:UE_SDKS_ROOT = (Resolve-Path ..\work\sdk).Path` before building there.

Open `ProductionContinues/ProductionContinues.uproject` in Unreal Engine 5.9 and press Play. Run `THALOS starten.cmd` for the staff entrance or `Pruefraum starten.cmd` for the Workshop demo. Both launchers use the editor under `%USERPROFILE%\Epic Games\UE_5.9` and fall back to `UnrealEditor.exe` on PATH. The ProductionContinues runtime module runs gameplay in PIE, editor game mode and packaged builds. Python is available for editor tooling.

To package a standalone Windows Development build, run the following command after the editor build. The executable and its supporting files are under `ProductionContinues/Saved/StagedBuilds/Windows`.

```powershell
& "$engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$project" -nop4 -unattended -platform=Win64 -clientconfig=Development -skipbuildeditor -build -cook -stage -pak -package
```

At gate 03, aim at the intercom and press E. Follow its yellow cable to the electrical box, press E to open it, then E to reset the breaker. Call again and walk through. At the pedestrian crossing, aim at each loaded trolley in turn and press E to push it aside. Once both stop, use E at the staff door. Approach the locked quality control door beyond the break room to release the guard on the outside ladder.

Return to the courtyard tables, look at the loose stone in the broken concrete and press E. Hold the right mouse button to see the trajectory and click the left button to throw at the ladder. A missed throw replenishes the stone. Press E at the lowered ladder and take the stairs to the service walkway.

After the fall, press Space once while LEERTASTE is visible to roll off the conveyor. The window lasts about two seconds. A miss restarts the ride on the belt. The prototype ends with free movement in the press hall.

In the F1 test menu use 9 to go to the trolleys, F2 to clear or restore them, F3 to approach quality control, F4 to try throwing, F5 to lower the ladder, F6 to start on the bridge, P to trigger the collapse, B to start on the belt and 1 to reset the arrival.

`AssetKits/ServiceAccess.blend` contains reusable modules for `Content/Kits/ServiceAccess`. The stair unit rises 162 cm over a 270 cm run along local -Y. Decks and railings span 200 cm. The press hall uses 600 cm bays and 300 cm conveyor sections. `AssetKits/Stamping.blend` provides the modules for `Content/Kits/Stamping`. Two deck sections pivot together as a single ramp. The conveyor and press share the clock in `Source/ProductionContinues/StampingLine.cpp`.

`THALOS_Tor03.blend` contains the entrance geometry with a packed texture atlas. Repeated modules share mesh data. The rain collection is hidden for editing. Lighting, collision, interactive objects and weather animation are set up in Unreal. The current entrance assets live under `Content/Arrival/Works` and the intercom, gate and PA audio under `Content/Arrival`.

The entrance is grouped under `Entrance` in the Outliner. Load the region around the origin in the World Partition editor if you closed it. When sharing changes include `Content/__ExternalActors__/THALOS` and `Content/__ExternalObjects__/THALOS` alongside the map and its assets.

- Use WASD to move and the mouse to look.
- Tap C to toggle sneaking. Hold C for 0.4 seconds to crawl, then tap C to stand up. Hold Shift while upright to sprint.
- Type A hears walking within 5 metres and sprinting within 15 metres, including behind it. Sneaking and crawling are quiet enough to evade hearing. The robot can still see you.
- Aim at the terminal buttons and left-click to classify a head.
- Look at a nearby locker and press E to hide. Press E again to exit.
- Press F1 to toggle the debug menu.

## Debug controls

Use Up and Down to select a row, Left and Right to jump between sections, and Enter to activate. Number keys work directly while F1 is open. Toggle 8 for player noise and 9 for robot vision. Close the menu with F1 to see the live map. The cyan circle shows the current hearing radius. The amber field turns red on visual contact. Grey areas block sight. The map scales to keep the player and the active robot in view.

`Werkhalle.blend` contains the current hall geometry. Earlier Blender scenes and the robot concept images are included for reference.

## Type A encounter

From spawn, turn left to face the red lights above door 03. Stay at least 1.45 m away. The encounter starts after two seconds when the door is in view. F2 replays it immediately. The player retains camera control throughout.

Roboter/A_Tuer_Mixamo.blend contains the full sequence with editable door shape keys and embedded sound. A_Mixamo.blend contains the isolated rig with five retargeted clips in the Action Editor. A_Breach.blend and A_Tuer.blend retain the first animation pass. A_Mixamo.fbx is the unrigged upload mesh. The game uses 24 fps transforms in Content/RobotMotion/actuator.json applied to the separate mechanical parts in Content/Breach. The sequence uses mirrored Hook Punch strikes with constrained wrist positions and a shortened Standard Walk stride. The chase uses Zombie Running. Running and Zombie Crawl remain separate Blender actions.

Impact frames are 24, 49, 66 and 100. The latch releases at 111. Walking spans 120–216 with 186 cm of travel. At frame 216 the robot starts looking for the player.

Press F1 then 4 to leave the locker, face door 03 from spawn and restart the entire encounter. F2 replays from the current viewpoint.

## Pursuit

After crossing the threshold, Type A runs toward visible players with the Mixamo Zombie Running cycle. A visible player within 1.06 m triggers a brief close-up with a mechanical sound, then the death screen. Press R to retry from the hatch encounter. F1 then 5 toggles both the scare and death for the session. With this disabled the chase still runs. The 100-degree field of view and cover rectangles are defined in Source/ProductionContinues/Pursuit.cpp for the Workshop layout. Update those rectangles when moving the cabinets, bench, conveyor or hatch.

Press E at a locker. Entering clears the last known target. The robot cannot track the player during the transition or while hidden. While the player hides, Type A walks a patrol through the workshop, hallway and pump room at 0.74 m/s using Standard Walk. After exiting, the robot needs fresh line of sight. F2 and F1 then 4 reset the chase along with the hatch.


## Hallway and pump room

Look for the green light between the two locker banks or press F1 then 6 (ZUM FLUR) to face the passage. This shortcut preserves the encounter state. Use F1 then 4 to start the encounter, then F1 then 6 to stage a pursuit. For repeated tests use F1 then 5 to turn off death.

The 8 m hallway leads to a 9 m by 8 m pump room. Circle the twin pumps to break sight, then double back through the same hallway. The pumps block both player movement and robot vision.

F1 then 7 cycles the lens between inverse (default), off and original. F1 then 0 toggles the accent spotlights and volumetric fog together. Both lighting modes use native resolution by default.

## Gameplay regression checks

Run each level in its own Development process. The test drives inputs after sampling. Check the log as well as the exit code because the editor can exit successfully after a failed assertion.

```powershell
foreach ($map in 'THALOS', 'Workshop', 'Line03') {
    $log = Join-Path (Split-Path $project) "Saved\Logs\Factory-$map.log"
    & "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project "/Game/$map" -game -unattended -nullrhi -nosound -usefixedtimestep -fps=45 -benchmark -benchmarkseconds=70 -FactorySmokeTest "-abslog=$log"
    if ($LASTEXITCODE -ne 0 -or !(Select-String -Quiet -LiteralPath $log -SimpleMatch 'Factory test PASSED')) {
        throw "Gameplay check failed on $map. See $log"
    }
}
```
