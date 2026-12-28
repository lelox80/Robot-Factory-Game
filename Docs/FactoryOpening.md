# Factory Opening

**Playtest on the feature branch.** Start `Factory Opening.cmd` with the current UE 5.9 Editor module, or launch the staged Windows Development game. The feature's game default is `/Game/FactoryOpening`. The original editor startup map, `THALOS starten.cmd` and the separate Factory Builder plans remain available.

## First run

Hold E facing the cart to push it clear. Try the shutter with E and read the display beside it. Trace the cable to the left, face the fuse handle and hold E until it clicks into place. Releasing early lets it slip back. You can also restore power before moving the cart. Return to the shutter and press E.

Look through the side window in the staff room and slide the latch below it with E. Back outside, check behind the ventilation equipment, climb with E, jump the service gap with Space and climb again. Follow the enclosed bridge towards the motor room. A collapse knocks you unconscious. After two attempts to open your eyes, you regain control with 18 health. Retrying the belt checkpoint skips the blackout and keeps the injury.

After the fall, leave the idle conveyor at its maintenance steps. Look for first aid, read the shift note, check the phone and release the conveyor bypass in the office. Cross Goods In. Follow the Transfer signs and use the panel below the yellow Release arrow. Reach Dispatch Control via the stair. Watch the high bay before descending. The lighting circuit is optional. Reach the crane, hoist the load and get to the personnel landing at S4. The back wall is the extension point.

Use WASD and the mouse, L for light, Shift for sprint, C for sneak or hold C to crawl. E interacts, hides and leaves a locker. With a throwable equipped, aim with right mouse and throw with left mouse. A lit, upright worker is easier to detect. R retries after death. Checkpoints are per session.

The opening starts with 6.5 seconds of sprint at the usual speed. A depleted reserve recovers in about three seconds when resting. A checkpoint retry restores the full reserve. Health and sprint bars fade at full strength. Interaction prompts show a key and action, with progress for held actions. Other maps retain their own tuning.

## Playtest controls

Open F1 and select Opening. Home starts over. F2 through F9 lead to personnel, bridge, belt, unit storage, carrier release, control, gallery and crane. R retries the current checkpoint. The Robot section toggles peaceful mode or damage. The Graphics section has the optional retro treatments. Setting `thalos.Lamp.LagMs` or `thalos.Lamp.Scatter` to zero isolates the respective effects.

## Editing the level

The map is a native Unreal level. It runs without a Python session. Move individual anchored objects in the editor and retain their unique `Kit_` tags. The nine start markers are on the walking surface. Guard paths use sequential Route markers. Lighting circuits use Grid and GridTube. Identical room parts share an editable OpeningBatch. The Pieces component holds their transforms. Collision-only batches remain invisible in game.

The authored files in Tools split the level into OpeningYard, OpeningFront, OpeningHorizon, OpeningDispatch and OpeningBay. BuildOpening provides the shared assembly functions. Dimensions use metres, with positive X pointing into the plant. Map changes made directly in Unreal must be preserved before regeneration. Building from scratch requires the assets produced by DispatchKitImport, ShiftDeskImport, WayfindingImport, EntryImport and HorizonImport. The saved assets ship with the project. See the [Horizon kit](../AssetKits/Horizon/README.md) for the road, trees and terrain.

Run these in PowerShell from the game root after building the Editor. Reauthor only when deliberately replacing the generated actors. Back up any hand edits to those actors first.

```powershell
$engine = "$env:USERPROFILE\Epic Games\UE_5.9\Engine"
$ue = "$engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$project = (Resolve-Path ProductionContinues\ProductionContinues.uproject).Path
$script = (Resolve-Path Tools\BuildOpening.py).Path
& $ue $project -run=pythonscript "-script=$script" -unattended -nullrhi -nosound -nop4 -ReauthorOpening
```

## Verification

Run the development checks separately. Inspect both the exit code and the fresh log. Look for `Factory test PASSED` or `Opening review finished`. The continuous test drives movement and use input from the gate to S4. Robot perception remains live and damage is disabled for that route. The normal smoke test checks damage, retry and individual encounter states.

```powershell
& $ue $project /Game/FactoryOpening -game -unattended -nullrhi -nosound -usefixedtimestep -fps=45 -benchmark -benchmarkseconds=119 -FactorySmokeTest
& $ue $project /Game/FactoryOpening -game -unattended -nullrhi -nosound -usefixedtimestep -fps=45 -benchmark -benchmarkseconds=340 -FactorySmokeTest -OpeningThrough
& $ue $project /Game/FactoryOpening -game -dx11 -RenderOffscreen -ResX=1280 -ResY=800 -NoScreenMessages -OpeningShots -usefixedtimestep -fps=45
& $ue $project /Game/FactoryOpening -game -dx11 -RenderOffscreen -ResX=1280 -ResY=800 -NoScreenMessages -OpeningIntroShots -usefixedtimestep -fps=45
```

The intro capture pass writes `Intro-*.png` under Saved/Screenshots and logs `Opening intro review finished`. Inspect the gate in both directions, the shutter display, the latch prompt and the eyelids during recovery.

## Local audio review

The opening detects each optional SoundWave at startup. Existing effects cover missing files. The private playtest kit includes stereo rain, dispatch ambience, blackout, wake, sight lock, search and hoist. The rain softens behind the staff entrance and inside the service bridge. Listen for the crane brake 4.6 seconds after pressing E. Only the rain and dispatch ambience loop.

Check authorized sources with `python -B Tools/ImportOpeningAudio.py`. Use the same script with the Unreal Python commandlet to import all seven files and a fresh commandlet with `-VerifyOpeningAudio` to validate them. To verify the fallback, run the usual smoke test on a checkout without the private kit. For an offline mix recording with the kit installed, run the development game with the following options.

```powershell
& $ue $project /Game/FactoryOpening -game -unattended -nullrhi -DeterministicAudio -AudioMixer -EnableSound -usefixedtimestep -fps=45 -FactorySmokeTest -OpeningAudioTest
```

Inspect the exit code, the test marker and `Saved/BouncedWavFiles/FactoryOpeningMix.wav`. The test uses checkpoint jumps, runs down the escape corridor and disables damage. It records only the game's master output. Keep individual sounds, recordings, staged builds and Builder saves outside version control. The local playtest recordings require a rights review before commercial distribution.
