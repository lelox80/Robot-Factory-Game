# Workshop systems bench

The bench is on the south wall of the test hall. The four machines are physical surfaces. Aim with the reticle, move to the next unit on foot and keep playing in first person. A remote link is the only perspective change. Launch Workshop with `-SystemsStart` to begin at the signal instrument.

## Play through

1. **Surveillance.** Use the left monitor to switch between the bench and dock cameras. Each has an independent line of sight, alarm, live feed and power switch. Isolate a channel to stop it seeing you. A thrown prop can also break the camera. Use F1 → Perception → Equip throwable (J), then hold the right mouse button to aim and click the left button to throw. A broken camera requires a station reset. Detection alerts a nearby active guard. A camera does not spawn a guard.
2. **Signal diagnostics.** The dashed reference and the live trace share a grid. Aim at a knob. Left click increases its setting and right click decreases it. Hold to repeat. Match frequency, phase and amplitude to latch the signal. The indicator above the patch bay changes.
3. **Patch bay.** Follow the crossed leads from each letter to its socket. Click one socket and then its counterpart on the other side. Right click releases the cable or disconnects a pair before the last connection. A wrong connection leaves the other pairs intact. The third correct connection powers the remote station.
4. **Telepresence.** Read the controls and select Take Control. Drive R04 with WASD, look with the mouse and follow the yellow guides into the low duct. Use E near the end switch to raise the shutter of the first aid locker beside the bench. R returns to the operator. Look at the kit and use E when injured. The human stays behind and remains vulnerable. The simulation continues. F1 interrupts the link. A death and restart reset the bench.

## F1 → Systems

| Key | Action |
| --- | --- |
| Insert | Walk up to the camera monitor |
| Delete | Start at signal diagnostics |
| C | Prepare a locked signal and start at the cabinet |
| Home | Prepare power and start at the remote station |
| Backspace | Clear the puzzles, repair both cameras and reset the crawler |

C and Home prepare prerequisites for isolated tests. To test the actual interlocks, start with Backspace, stay in the room and walk between the instruments. The filter defaults to PS1 Balanced. Page Up / Page Down cycle the presets and End switches filtering off.

In the Workshop F1 menu, H inflicts a test injury, R restores health, K drains stamina and J equips a throwable. With the menu closed, R returns from a remote link or restarts after death.

## Implementation

The Workshop host assembles this prototype at runtime. It does not modify the main map or save state between launches. The cabinet, CCTV mounts, low duct and crawler use test geometry. The case comes from the editable terminal kit. The puzzle uses a schematic patch surface with three pairs. It does not simulate mains wiring.

- `FLabSurface` reuses the appliance glass, stencil and pixel typeface. Coordinates are local to the front face. A visibility trace rejects blocked clicks. `FSignalScope` and `FPatchBay` own their state and can run without a renderer.
- `FWatchCamera` tests the real operator even while the remote view is active. Only the selected powered video channel captures frames, at up to 8 Hz and 320 × 240. Direct sight, alert time and projectile impacts remain independent of video updates.
- `FTelepresence` moves the view target and sweeps a separate chassis. The controller retains its original pawn. The test lead limits travel to seven metres. F1, return, death and shutdown release the input locks.
- `FServiceLab` connects the state machines. Placement and the first-aid reward are specific to this bench. Move the anchors and supply the intended machine response before reusing a test in another level.

## Verification

Use the standard Workshop smoke command with `-SystemsTest` and a rendered viewport. Add `-FactoryShots` to save the bench, waveforms, patch attempts, camera views, remote drive and switch. Test regular Workshop, Line03, FactoryBlockout and THALOS separately. Keep the existing terminal, filter cycle and lens checks. Require exit code 0 and `Factory test PASSED`.
