# Production Continues

## Flooded pump works

In Workshop press **F1**, then **Tab** to reach the [diving route](Docs/WorkshopAccess.md#tab--flooded-pump-works), or start with `-FloodStart`. Toggle the light with **L**. Swim with **WASD**, dive with **C / Ctrl**, rise with **Space**, face a ledge and tap **Space** to pull up, and hold **Shift** for faster strokes. Surface in the middle shaft to catch your breath. Try **right click** underwater.

## Workshop service wing

In Workshop press **F1**, then **D** to try the door and tool cart, **F10** to try a tall cabinet, **A** to watch the guard break through the barricade, **S** to recover a damaged unit's memory or **W** to reach the screwdriver. Grab a barricade with **E**, **left click** or **B**. Hold **A / D** to move the cart, or brace against the cabinet from either side and hold **W**. Tap **E** or **left click** on the handle to swing the door, or hold and use **W/S**. Hold **Shift** while crawling for a faster, louder pace. Try **F1 → Insert** for the new CRT camera keyboard. The card reader and the robot control desk are independent. See the [service wing playtest](Docs/WorkshopAccess.md) for controls, location and reset.

## Workshop systems

Open Workshop and choose **F1 → Systems**. Use **Delete** to start at the oscilloscope. Look at each knob and scroll to match the traces. Open the cabinet with **E**, patch the leads and use **CLOSE** to shut it. Press **F1**, then **Home** to reach the independent robot console without changing the wiring. Select **TYPE A** or **R04** and pull **CONTROL**. Drive with WASD and the mouse. Press **R** to resume peaceful patrol at the current position or park R04. Toggle pursuit with **F1 → P**. See [controls and placing individual stations](Docs/WorkshopSystems.md).

## Workshop terminal

PS1 Balanced 432p is the default. Use **Page Up / Page Down** while playing to compare the [nine retro presets](Docs/WorkshopTerminal.md#retro-playtest). **End** switches them off. For a direct start at the monitor, append `-LineDeskStart` to the Workshop game command.

Run **Pruefraum starten.cmd**. Use **F1 → Test hall → Go to line terminal** (Q) or walk to the screen right of the X-ray station. Aim and left-click. Try Messages, Recordings and Line Control. Use F1 then X to reset. See the [terminal guide](Docs/WorkshopTerminal.md) to generate the optional local test voices or reuse the actor.

Start from the existing checkout and the latest accepted `main`. See [Working with branches and temporary worktrees](Docs/Studio/Branches.md) before switching tasks or restoring a test from GitHub.

## Gate 03

Use main as the starting point for new work. Open **THALOS starten.cmd** after building the editor. The main level includes the weathered exterior, storm sky, Worker movement and staff lockers. Press **L** for the flashlight. Use **F1 → Staff entrance → Go to lockers** and **E** to hide or leave. **F1 → Workshop tests** adds temporary practice stations. Reset arrival to clear them. Robot encounters remain in Workshop.

See [Weathered kit](AssetKits/Weathered/README.md) and [Storm sky](AssetKits/Storm/README.md) for editable art. The six staff storage meshes are in `Content/Kits/StaffStorage`. Their source and import tools are in `Kit`.

## Factory Builder 0.1

Open **Factory Builder.cmd** to edit the separate FactoryBlockout example in UE 5.9. For a fresh checkout, build the editor module as below first. Open **Tools → Factory Builder → Open builder** to restore the palette. Save your own map copy before changing the layout. See the [German building guide](Docs/FactoryBuilder.md) for connected rooms, stairs, spline decks, asset requests and editing the Blender kit.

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

Look at a loose stone, enamel cup, tin or flask and press E. Hold the right mouse button for a translucent trajectory and click the left button to throw. A missed throw returns the item to its original position. Once the guard has opened, hit the sliding ladder section, press E at the lowered ladder and take the stairs to the service walkway.

After the fall, press Space once while SPACE is visible to roll off the conveyor. The window lasts about two seconds. A miss restarts the ride on the belt. The landing leaves 12 health. A red edge effect and heartbeat indicate injury. Use E on the green first-aid case on the tool cabinet to heal. Sprinting to exhaustion causes panting, desaturation and slight blur until recovery.

The F1 group Vitals provides H for critical injury, J for healing and K for exhaustion. The new props are in `AssetKits/Field.blend` and `Content/Kits/Field`. The character Blueprint owns the sprint meter. `Vitals.cpp` uses its recovery state for feedback and sprint gating.

In the F1 test menu use 9 to go to the trolleys, F2 to clear or restore them, F3 to approach quality control, F4 to try throwing, F5 to lower the ladder, F6 to start on the bridge, P to trigger the collapse, B to start on the belt and 1 to reset the arrival.

`AssetKits/ServiceAccess.blend` contains reusable modules for `Content/Kits/ServiceAccess`. The stair unit rises 162 cm over a 270 cm run along local -Y. Decks and railings span 200 cm. The press hall uses 600 cm bays and 300 cm conveyor sections. `AssetKits/Stamping.blend` provides the modules for `Content/Kits/Stamping`. Two deck sections pivot together as a single ramp. The conveyor and press share the clock in `Source/ProductionContinues/StampingLine.cpp`.

`THALOS_Tor03.blend` contains the entrance geometry with a packed texture atlas. Repeated modules share mesh data. The rain collection is hidden for editing. Lighting, collision, interactive objects and weather animation are set up in Unreal. The current entrance assets live under `Content/Arrival/Works` and the intercom, gate and PA audio under `Content/Arrival`.

The entrance is grouped under `Entrance` in the Outliner. Load the region around the origin in the World Partition editor if you closed it. When sharing changes include `Content/__ExternalActors__/THALOS` and `Content/__ExternalObjects__/THALOS` alongside the map and its assets.

- Use WASD to move and the mouse to look.
- Tap C to toggle sneaking. Hold C for 0.4 seconds to crawl, then tap C to stand up. Hold Shift while upright to sprint.
- Type A hears walking within 5 metres and sprinting within 15 metres, including behind it. Sneaking and crawling are quiet enough to evade hearing. The robot can still see you.
- Aim at the terminal buttons and left-click to classify a head.
- Look at a nearby locker and press E to hide. Press E again to exit.
- Press F1 to open the debug menu. Click a section on the left and an action on the right. Scroll either list with the mouse wheel. Click Close or press F1 again to return to the game. Arrow keys, Enter and the shortcuts shown next to each action also work.

## Debug controls

Use Up and Down to select a row, Left and Right to jump between sections, and Enter to activate. Number keys work directly while F1 is open. Toggle 8 for player noise and 9 for robot vision. Close the menu with F1 to see the live map. The cyan circle shows the current hearing radius. The amber field turns red on visual contact. Grey areas block sight. The map scales to keep the player and the active robot in view.

`Werkhalle.blend` contains the current hall geometry. Earlier Blender scenes and the robot concept images are included for reference.

## Type A encounter

From spawn, turn left to face the red lights above door 03. Stay at least 1.45 m away. The encounter starts after two seconds when the door is in view. F2 replays it immediately. The player retains camera control throughout.

Roboter/A_Tuer_Mixamo.blend contains the full sequence with editable door shape keys and embedded sound. A_Mixamo.blend contains the isolated rig with five retargeted clips in the Action Editor. A_Breach.blend and A_Tuer.blend retain the first animation pass. A_Mixamo.fbx is the unrigged upload mesh. The game uses 24 fps transforms in Content/RobotMotion/actuator.json applied to the separate mechanical parts in Content/Breach. The sequence uses mirrored Hook Punch strikes with constrained wrist positions and a shortened Standard Walk stride. The chase uses Zombie Running. Running and Zombie Crawl remain separate Blender actions.

Impact frames are 24, 49, 66 and 100. The latch releases at 111. Walking spans 120–216 with 186 cm of travel. At frame 216 the robot starts looking for the player.

Press F1 then 4 to leave the locker, face door 03 from spawn and restart the entire encounter. F2 replays from the current viewpoint.

## Pursuit

After crossing the threshold, Type A runs toward visible players. F1 → Robot → Peaceful keeps patrols running and disables tracking and capture. The separate Jump scare and death switch keeps pursuit active when death is disabled. A capture within 1.06 m leads to the death screen. Press R to retry.

Press E at a locker. Entering clears the last known target. The robot cannot track the player during the transition or while hidden. While the player hides, Type A walks a patrol through the workshop, hallway and pump room at 0.74 m/s using Standard Walk. After exiting, the robot needs fresh line of sight. F2 and F1 then 4 reset the chase along with the hatch.


## Hallway and pump room

Look for the green light between the two locker banks or press F1 then 6 (Go to hallway) to face the passage. This shortcut preserves the encounter state. Use F1 then 4 to start the encounter, then F1 then 6 to stage a pursuit. For repeated tests use F1 then 5 to turn off death.

The 8 m hallway leads to a 9 m by 8 m pump room. Circle the twin pumps to break sight. Walk through the green-lit opening beyond them to enter the 24 m by 24 m test hall in the same level.

## Workshop sandbox

The Worker movement trial is enabled in Workshop and the separate FactoryBlockout template. Press Space to jump while standing or sprinting. A jump costs 12% of the sprint meter. The quick time drill owns Space while active. Tap C to sneak, hold C to crawl and tap C again to request standing. L toggles the character flashlight. V switches to the observation camera. Hold left Alt and move the mouse to orbit the character. Switch back to first person before aiming at props.

The default jump reaches 80 cm. With empty hands, face a ledge and tap Space within about a metre. Low crates use a two-hand step-up. Above 126 cm and up to 210 cm the worker catches the edge and hangs. Tap Space four more times in quick succession to pull up. Pausing lets you sink back into the hang. C releases the edge. F1 → Movement → Pull-up key presses changes the tap count between four, six and two.

The Workshop sprint reserve is 25% larger. Hanging draws from the same reserve. A fresh jump leaves about 5.3 seconds to finish tapping. At zero stamina the hands slip and gravity takes over. The worker breathes heavily during recovery. Use F1 → Vitals → Drain stamina to hear the breathing without climbing.

For a narrow waist-high rail, sprint straight at it and press Space during the last 1.6 m to swing the legs sideways over it. F1 → Test hall offers the existing pallets (F6), a 210 cm stack (B), a sprint rail (G) and a 225 cm negative control (T).

F1 → Movement offers the flashlight, jump height, observation camera, extra camera motion, slow motion, capsule display, movement speed and a preview of the two low stances. Cycle the preview at rest on open floor. Movement cancels it. Additional [Worker rig details](Tools/Gameplay.md) cover the model and pose driver.

Open F1 → Test hall and click a station. F3 takes you to the entrance. F4 leads to the throwing bench. Pick up a prop with E, hold the right mouse button and throw with the left. A hit changes the light above that target from red to green. F5 leads to ducts with 102 cm and 88 cm clearance. Hold C to crawl. F6 shows obstacles at 60, 105 and 155 cm for the jump, step-up and pull-up. F7 starts an injured player near a first-aid case. F8 replenishes the three kits and resets the loose items and targets. F9 starts a timed Space press using the same input window as the belt escape.

Use the [mechanics guide](Tools/Gameplay.md) for shared systems, test coverage and the next architecture review.

F1 then 7 cycles the lens between inverse (default), off and original. F1 then 0 toggles the accent spotlights and volumetric fog together. Both lighting modes use native resolution by default.

## Factory Builder editor checks

Use the development editor from the project root. Each test opens the saved template in its own unattended session and exits without saving. The palette test also needs the startup flag. The commandlet alone cannot exercise editor selection, duplication and undo.

```powershell
$checks = [ordered]@{
    CheckFactoryBuilder = "BUILDER-QA PASSED"
    CheckBuilderTransactions = "BUILDER-TXN PASSED"
    CheckBuilderPalette = "BuilderPalette PASSED"
}
foreach ($test in $checks.Keys) {
    $script = (Resolve-Path "Tools/$test.py").Path
    $log = Join-Path (Split-Path $project) "Saved\Logs\$test.log"
    $flags = @("-FactoryBuilderQA", "-nullrhi")
    if ($test -eq "CheckBuilderPalette") { $flags = @("-FactoryBuilder", "-dx11", "-RenderOffScreen") }
    & "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project /Game/FactoryBlockout @flags -NoAutoSave -multiprocess -unattended -nosound -nop4 -NoSplash "-abslog=$log" "-ExecutePythonScript=$script"
    if ($LASTEXITCODE -ne 0 -or !(Select-String -Quiet -LiteralPath $log -SimpleMatch $checks[$test])) {
        throw "Editor check failed. See $log"
    }
}
```

## Gameplay regression checks

Run each level in its own Development process. The test drives inputs after sampling. Check the log as well as the exit code because the editor can exit successfully after a failed assertion.

```powershell
foreach ($map in 'THALOS', 'Workshop', 'Line03', 'FactoryBlockout') {
    $log = Join-Path (Split-Path $project) "Saved\Logs\Factory-$(Split-Path $map -Leaf).log"
    & "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project "/Game/$map" -game -unattended -nullrhi -nosound -usefixedtimestep -fps=45 -benchmark -benchmarkseconds=119 -FactorySmokeTest "-abslog=$log"
    if ($LASTEXITCODE -ne 0 -or !(Select-String -Quiet -LiteralPath $log -SimpleMatch 'Factory test PASSED')) {
        throw "Gameplay check failed on $map. See $log"
    }
}
```
