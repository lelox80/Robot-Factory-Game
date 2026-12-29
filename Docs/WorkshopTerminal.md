# Workshop terminal

Open Workshop from **Pruefraum starten.cmd**. The third CRT stands to the right of the X-ray station. In the F1 menu, choose **Test hall → Go to line terminal** (Q). To reset this station, use **Test hall → Reset terminal and line** (X). These are workshop navigation tools. The terminal has no keyboard shortcuts.

Aim at a row in first person and left-click. Walk freely and look away at any time. There is no separate cursor, camera change, pause or interaction mode. A bright frame and a pointer show the selected row. Amber rows issue commands to the line.

- **Messages** offers two replies and a short conversation. Try both routes and follow the reference to the shift log. The sender is deliberately unidentified. This is sample dialogue for playtesting.
- **Recordings** contains a voice message and a shift log. Play, pause, resume, restart or return to the archive. Looking away leaves the speaker on. Leaving a recording page stops it. The sound comes from the console and falls away with distance. Each recording has a transcript.
- **Line control** shows the actual carrier or scanner state. Start a test run to feed heads continuously without grading, hold the line in motion and resume it. Ending a test run returns to manual inspection on the normal station. Starting a test run clears a pending verdict without scoring it. The original inspection is unchanged before the first command.
- Switch to a held object, stand farther than 185 cm away, hide, open the debug menu or move behind an obstruction. The terminal should not accept a click. A death or a full restart clears the session. A trip back to the terminal with Q keeps it.

## Retro playtest

PS1 Balanced 432p is the provisional default. In a development build, launch Workshop with `-LineDeskStart` for a quick comparison or add `-RetroFilter=0` for an unfiltered reference. Use Page Up to move down this table and Page Down to go back. End switches the filter off. F1 → Graphics shows the current preset. Click Retro filter or press F to step forward. Shift + F steps back.

| Preset | ID | What to compare |
| --- | --- | --- |
| Off | 0 | Native reference |
| 15-bit dither | 1 | Original fine colour pattern |
| PS2 Soft 540p | 7 | Soft edges, warm midtones and highlight spill |
| PS1 Balanced 432p | 4 | Grid with some continuous detail retained on thin silhouettes |
| PS1 Grit 360p | 5 | Stronger dither, cooler darks and warmer lit metal |
| 288p + dither | 2 | Original coarse point samples |
| PS1 Raw 240p | 6 | Coarsest grid and strongest dither |
| PS2 Video 480i | 8 | Spatial approximation of interlaced video with colour bleed and no temporal flicker |
| Composite CRT | 3 | Chroma spread, grain and scanlines |
| RGB Monitor | 9 | Staggered phosphor stripes and defined scanlines |

These are stylized displays. The resolution names describe the scene sampling grid. Use the normal 100% render scale when comparing text. The 1 and 2 debug keys reduce the resolution before post-processing. Press 3 to restore it.

The masks follow the monitor meshes. Call `FFactoryGame::RegisterDisplay` on each opaque glass component during station setup, including any newly streamed screens. The controller reserves stencil 73 in the custom depth pass while a filter is active. The material tests visible depth before lens distortion. Keep the cabinet outside the mask. Slate and the close camera prompts retain their own resolution.

The local 5 × 7 typeface in `TerminalFont.h` covers printable ASCII. Use short lines of up to about 32 characters and check playback time, text and highlighted choices at normal distance. Longer lines compress horizontally. The shell uses the existing UVs, nearest texture sampling and a 256 × 256 atlas with 15-bit colour followed by JPEG quality 54 and 4:4:4 chroma. The PNG stores the decoded result. `AssetKits/Terminal/TerminalAtlas.py` reproduces it. Update the packed image in the Blender source if the atlas changes.

To reimport only this atlas and the example station header, use `Tools/BuildWorkshopTerminal.py` with `-TerminalArtOnly`. Add `-VerifyTerminal` to check without writing. To regenerate the post-process material use `Tools/RetroFilters.py` with `-AllowCommandletRendering -dx11`. Use the same Unreal Python command shown below and substitute the appropriate script and flags.

## Reuse in another area

1. Duplicate the **K03 - Line terminal** actor in Workshop to retain the housing, screen and speaker. Place the origin at screen centre, facing local negative X. The stand reaches 145 cm below the origin. Leave the 64 × 50 cm glass unobstructed. The editable housing and atlas live in `AssetKits/Terminal/`. The lamp in Workshop is separate.
2. Duplicate `/Game/Kits/Terminal/DA_WorkshopLine` or create a TerminalProgram data asset. Set the actor's Program and Circuit. Keep one asset per shared script, or give each workstation its own. The first page is home. Give each page a unique ID, a short heading, up to three lines of English body text and up to three choices. Preview text from typical interaction distance. Use short phrases and explicit line breaks. Split long passages across pages.
3. On each choice, set Destination to a page ID. None stays on the page. A non-empty Command also broadcasts OnCommand, which can be handled in Blueprints. Navigation without a command is read-only. Add a visible Back choice on every page other than home. A Recording reserves rows one and two for transport controls. Use the remaining choice for Back.
4. Insert `{field}` placeholders and set values per actor with SetField. The optional state field occupies the top-right corner. An unassigned recording makes the page a normal text page. A recording with an unavailable local package leaves the transcript readable. Use finite, non-looping SoundWaves. Keep clips in a cooked content directory such as `/Game/Kits/`, since the demo permits untracked private recordings. Avoid hard references to private clips.
5. The host scenario calls Drive once per frame with the current eye, view direction, pawn, interaction permission, a single left-click edge and elapsed time. The actor owns the hit test, sightline, page, sound and display cache. Gate clicks during menus, throws, traversal and death. Consume the click before other interactions. Use either the returned command or the Blueprint event for a machine. In Workshop, FWorkshop::UpdateTerminals publishes line state and handles Hold and TestRun for the Inspection circuit. Other maps need their own registration and machine binding. Register newly streamed terminals on load and remove them on unload. ResetSession clears the local fields, dialogue and playback. The host resets its machine separately.

## Local playback and authoring

The two English test recordings use the same local Windows voice. Their raw takes, WAVs and imported Local SoundWaves stay out of public Git. A new checkout can regenerate them with PowerShell 7, Microsoft Zira Desktop, Python 3 and NumPy. Build the matching Editor target first. Run from the game repository.

```powershell
pwsh -NoProfile -File Tools/BuildTerminalAudio.ps1
$editor = "$env:USERPROFILE\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$project = (Resolve-Path ProductionContinues/ProductionContinues.uproject).Path
$script = (Resolve-Path Tools/BuildWorkshopTerminal.py).Path
& $editor $project -run=pythonscript "-script=$script" -TerminalAudioOnly -unattended -nullrhi -NoSound
& $editor $project -run=pythonscript "-script=$script" -VerifyTerminal -unattended -nullrhi -NoSound
```

The expected markers are `WORKSHOP TERMINAL AUDIO READY` and `WORKSHOP TERMINAL VERIFIED`. With no mode flags the authoring script rebuilds the example kit, replaces the example program and saves Workshop. Duplicate customized content first. The terminal actor does not modify the main level.

## Regression checks

Use `-TerminalTest -TerminalLooks -FactoryShots` on a rendered Workshop smoke run with the default filter to capture the same paused transcript while cycling through every preset. Check the desk, the X-ray glass and the surrounding metal. Repeat the regular interaction run with `-RetroFilter=6` for the strongest effect. Use `-RetroShots` on its own for the F1 and lens reset checks.

Run the standard Workshop and Line03 smoke checks. For the dedicated terminal traversal, add `-TerminalTest` to the Workshop smoke command. To test the actual mixer, use the following command and repeat with `-TerminalFullTape` to let the entire shift recording finish. Look for zero exit status and `Factory test PASSED`.

```powershell
& $editor $project /Game/Workshop -game -dx11 -RenderOffscreen -unattended -UnattendedSound -AudioMixer -FactorySmokeTest -TerminalTest -TerminalAudioTest -usefixedtimestep -fps=45
```
