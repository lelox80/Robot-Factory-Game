# Workshop systems bench

The four machines sit against the south wall of the test hall. Start Workshop with `-SystemsStart` to face the oscilloscope. Walk between instruments in first person. The reticle targets the actual buttons, levers, knobs and plugs. Only remote operation changes your view. Use **E** or **left click** to operate hardware, and the **mouse wheel** for rotary controls.

## Play through

1. **Surveillance.** Press BENCH or DOCK under the left CRT to select a live camera. The needle shows how close that camera is to raising an alarm. The lever cuts or restores power to the selected camera. A broken lens needs a station reset. To try a physical hit, use F1 → Perception → Equip throwable (J), hold the right mouse button to aim and left click to throw. Detection alerts a nearby active guard.
2. **Oscilloscope.** Aim at a ribbed knob. Scroll up or down to turn its pointer one stop at a time. Match the solid green trace to the dashed amber reference using frequency, phase and amplitude. Three pilot lights confirm the settings. A match latches the signal and releases the cabinet lock.
3. **Power cabinet.** Look at the doors and press E. Wait for both leaves to swing clear. Follow a wire from its feed letter to the parked plug. Take it with E, aim at a socket on the right and press E again. Right click to cancel a held lead or unplug a connection before the last pair. A misplaced plug springs back. The third correct connection supplies R04.
4. **Telepresence.** Check the crawler's view in the right CRT and operate the orange lever. Use WASD and the mouse to follow the yellow guides through the duct. Press E at the end switch to open the first aid locker. Press R to return and E to collect the kit if injured. The human stays behind and remains vulnerable while time advances. F1 interrupts the link. A death and restart reset the bench.

## F1 → Systems

| Key | Action |
| --- | --- |
| Insert | Walk up to the camera monitor |
| Delete | Start at the oscilloscope |
| C | Prepare a locked signal and approach the cabinet |
| Home | Prepare power and start at the remote station |
| Backspace | Clear the puzzles, repair both cameras and reset the crawler |

C and Home prepare prerequisites for isolated tests. To test the actual interlocks, start with Backspace, stay in the room and walk between the instruments. The filter defaults to PS1 Balanced. Page Up / Page Down cycle the presets and End switches filtering off.

In the Workshop F1 menu, H inflicts a test injury, R restores health, K drains stamina and J equips a throwable. With the menu closed, R returns from a remote link or restarts after death.

## Implementation

The Workshop host assembles this prototype at runtime. It does not modify the main map or save state between launches. The video cases come from the editable terminal kit. The instrument assemblies use local pivots, centimetre dimensions and instanced geometry. Leads follow the plug along curved paths with a short spring return. The duct and crawler are test geometry.

- `FLabSurface` projects the reticle to the depth of the dial caps, switch handles and plugs. Visibility traces account for both moving door leaves. `FSignalScope` and `FPatchBay` own independent state and can run without a renderer.
- `FLabParts` groups stamped parts by shape and finish. `M_BenchEnamel` uses light-dependent print and a separate emissive rectangle for each CRT. The power cabinet is entirely non-emissive apart from its individual lamp meshes. Rebuild the material with the UE Python commandlet and `Tools/BuildBenchEnamel.py` with `-AllowCommandletRendering`.
- `FWatchCamera` tests the real operator even during remote control. The selected powered camera and powered R04 preview capture at up to 8 Hz and 320 × 240 when viewed from the aisle. Direct sight, alarm timing and impacts are independent of video updates.
- `FTelepresence` moves the view target and sweeps a separate chassis. The controller retains its original pawn. The test lead limits travel to seven metres. F1, return, death and shutdown release the input locks.
- `FServiceLab` connects the state machines. Placement and the first-aid reward are specific to this bench. Move the anchors and supply the intended machine response before reusing a test in another level.

## Verification

Use the standard Workshop smoke command with `-SystemsTest` and a rendered viewport. Add `-FactoryShots` to save the bench, waveforms, patch attempts, camera views, remote drive and switch. Test regular Workshop, Line03, FactoryBlockout and THALOS separately. Keep the existing terminal, filter cycle and lens checks. Require exit code 0 and `Factory test PASSED`.
