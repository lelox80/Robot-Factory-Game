# Workshop terminal

Open Workshop from **Pruefraum starten.cmd**. The third CRT stands to the right of the X-ray station. In the F1 menu, choose **Test hall → Go to line terminal** (Q). To reset this station, use **Test hall → Reset terminal and line** (X). These are workshop navigation tools. The terminal has no keyboard shortcuts.

Aim at a row in first person and left-click. Walk freely and look away at any time. There is no separate cursor, camera change, pause or interaction mode. A thick outline and a stripe show the selected row. Amber rows issue commands to the line.

- **Messages** offers two replies and a short conversation. Try both routes and follow the reference to the shift log. The sender is deliberately unidentified. This is sample dialogue for playtesting.
- **Recordings** contains a voice message and a shift log. Play, pause, resume, restart or return to the archive. Looking away leaves the speaker on. Leaving a recording page stops it. The sound comes from the console and falls away with distance. Each recording has a transcript.
- **Line control** shows the actual carrier or scanner state. Start a test run to feed heads continuously without grading, hold the line in motion and resume it. Ending a test run returns to manual inspection on the normal station. Starting a test run clears a pending verdict without scoring it. The original inspection is unchanged before the first command.
- Switch to a held object, stand farther than 185 cm away, hide, open the debug menu or move behind an obstruction. The terminal should not accept a click. A death or a full restart clears the session. A trip back to the terminal with Q keeps it.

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

The expected markers are `WORKSHOP TERMINAL AUDIO READY` and `WORKSHOP TERMINAL VERIFIED`. Without either option the authoring script rebuilds the example kit, replaces the example program and saves Workshop. Duplicate customized content first. The terminal actor does not modify the main level.

## Regression checks

Run the standard Workshop and Line03 smoke checks. For the dedicated terminal traversal, add `-TerminalTest` to the Workshop smoke command. To test the actual mixer, use the following command and repeat with `-TerminalFullTape` to let the entire shift recording finish. Look for zero exit status and `Factory test PASSED`.

```powershell
& $editor $project /Game/Workshop -game -dx11 -RenderOffscreen -unattended -UnattendedSound -AudioMixer -FactorySmokeTest -TerminalTest -TerminalAudioTest -usefixedtimestep -fps=45
```
