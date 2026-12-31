# Workshop systems bench

The four machines sit against the south wall of the test hall. Start Workshop with `-RobotStart` to face the independent robot console or `-SystemsStart` for the oscilloscope. Walk between instruments in first person. The reticle targets the actual buttons, levers, knobs and plugs. Only remote operation changes your view. Use **E** or **left click** to operate hardware, and the **mouse wheel** for rotary controls.

Press **R** to leave robot control or close the patch cabinet. The old Unreal debug binding for restarting the map on R has been removed. The operator stays at the console, the robot resumes local control from its current position and the bench retains its state. **F1 → Backspace** remains the explicit station reset.

## Play through

1. **Surveillance.** Press **PREV** or **NEXT** on the keyboard below the curved CRT with **E** or **left click**. Both keys wrap between the two feeds, **01 BENCH** and **02 DOCK**. Only the pressed key moves. The independent [memory reader](WorkshopAccess.md) uses the same tube above a cartridge deck. The needle shows how close that camera is to raising an alarm. The lever cuts or restores power to the selected camera. On impact the camera sparks, falls and swings from its lead. Only a station reset repairs it. To try a physical hit, use F1 → Perception → Equip throwable (J), hold the right mouse button to aim and left click to throw. The exposure meter still works in peaceful mode. Detection alerts a hostile guard.
2. **Oscilloscope.** Aim at a ribbed knob. Scroll up or down to turn its pointer one stop at a time. Match the solid green trace to the dashed amber reference using frequency, phase and amplitude. Three pilot lights confirm the settings. A match latches the signal and releases the cabinet lock.
3. **Power cabinet.** Look at the doors and press E. Wait for both leaves to swing clear. Follow a wire from its feed letter to the parked plug. Take it with E, aim at a socket on the right and press E again. Right click to cancel a held lead or unplug a connection before the last pair. A misplaced plug springs back. Close the doors using **E** on the lower **CLOSE** handle or **R** while aiming at the open cabinet. A loose lead returns to its seat. Connected leads stay in place, even after the last pair completes the circuit. Press **E** on the doors to reopen.
4. **Type A.** The console is available immediately, independent of both puzzles. Select **TYPE A** on the right console and pull **CONTROL** with E. WASD moves the actual guard. Aim with the mouse. The amber image comes from its head sensor. If you connect before the breach finishes, the test hall moves the bulkhead to its final state so the guard can walk. Press **R** to return to the operator. Watch the guard resume AI patrol from its last position.
5. **R04.** Select **R04**, then pull **CONTROL**. Drive along the yellow guides through the duct, face the end switch and press **E**. The first aid locker opens. Press **R** to release the crawler. It stays where you parked it. Use CONTROL to reconnect there or reset the systems to return it to the dock. Collect the kit with E if injured.

Workshop starts peaceful. To enable pursuit, open **F1** and toggle **P**. Your body remains in the room during a link and can be caught when pursuit is enabled. Both robots use a faster mouse response. The sensor identifies up to three visible objects with small amber brackets. **[R] Exit view** returns you to the controls. F1 interrupts control. A death and restart reset the bench. Your usual filter returns when you leave the robot.

## F1 → Systems

| Key | Action |
| --- | --- |
| Insert | Walk up to the camera monitor |
| Delete | Start at the oscilloscope |
| C | Prepare a locked signal and approach the cabinet |
| Home | Go directly to robot control, preserving both puzzles |
| Backspace | Clear the puzzles, repair both cameras and reset both links and any placed stations |

C prepares the oscilloscope signal for an isolated wiring test. Home leaves all connections and dials untouched. To test the signal lock, start with Backspace, stay in the room and walk between the instruments. The filter defaults to PS1 Balanced. Page Up / Page Down cycle the presets and End switches filtering off.

In the Workshop F1 menu, H inflicts a test injury, R restores health, K drains stamina and J equips a throwable. With the menu closed, R returns from a remote link or restarts after death.

## Place stations in another level

1. Drag **Factory Station** from Place Actors into the level. Set **Station → Kind**. The box previews the footprint. Set the pivot on the floor, leave scale at one and rotate about Z until the arrow points into the operator aisle. Allow clearance for both door leaves. Light the face from the aisle so the printed scales stay legible. Game geometry appears at Play.
2. Leave **Source** empty for independent use. To link equipment, pick the upstream actor with the eyedropper. For the Workshop sequence, select the oscilloscope as the cabinet source and leave teleoperation independent. To require a powered console in another layout, assign the cabinet explicitly as its source. Keep chains free of loops. The surveillance console is independent.
3. Edit the local **Camera One** and **Camera Two** transforms for surveillance. Each camera looks along its local +X axis. For teleoperation, drag **Dock** and **Relay** to clear floor points at the same elevation. Keep the relay within seven metres of the dock. Allow room for the crawler and the one-metre-wide relay frame. Reserve patrol lanes or add a navigation modifier around the cabinet footprint before building paths.
4. Bind an event to **On Output Changed** to drive a level device such as a motor or shutter. **On Alarm Changed** reports local detection and **On Control Changed** reports a live link. Read **Output**, **Alert** and **Driving** for initial state. Call **Set Enabled** to cut or restore power and **Reset Station** to clear progress. **Set Source** changes the input during play. Disconnecting it explicitly allows independent use. Destroying a linked supply leaves the circuit off.

| Kind | Output becomes true when powered and |
| --- | --- |
| Surveillance | Both camera heads are isolated or broken |
| Oscilloscope | All three controls match the reference |
| Power Cabinet | The last plug seats correctly |
| Teleoperation | R04 resets the local relay |

Use the project character or a locally controlled `ACharacter` with a camera and Character Movement. A plain level needs no Workshop tags to run placed units. Provide a central reticle and the usual mouse and keyboard inputs. A level with its own throw system can pass the struck actor to **Strike Camera**. The R04, its relay and both camera mounts belong to individual stations. Type A requires the host's existing guard, rig and navigation, available in Workshop. Desks share that guard. Where it is absent, R04 is selected and Type A is offline.

## Implementation

- `AFactoryStation` installs one instrument in a local coordinate frame. `FStationSet` manages registration, input and removal. `WorkshopBench.cpp` supplies the example layout, duct, lighting and first aid prize. No changes to the main level are required.
- `FLabSurface` projects the reticle to the depth of knobs, switches and plugs. `FLabParts` batches hardware by shape and finish. `M_BenchEnamel` samples the existing JPEG-baked terminal atlas. Scales and labels stay separate from the coarse metal finish.
- `FWatchCamera` tests the real operator during remote control. The selected powered camera and the remote preview capture at up to 8 Hz and 320 × 240 when viewed. Detection and impacts run independently of video updates.
- `FRobotRecognition` collects named targets when the link starts. It projects visible candidates and tests line of sight from the sensor. Only the operator sees these labels.
- `FTelepresence` moves the view target while the controller retains its original pawn. `M_RobotOptics` is local to the robot camera. R, F1, power loss, reset and shutdown release control. To regenerate the materials, run the UE Python commandlet separately for `Tools/BuildBenchEnamel.py` and `Tools/RobotOptics.py` with `-AllowCommandletRendering`.

## Verification

Use the standard Workshop smoke command with `-SystemsTest` and a rendered viewport. Add `-FactoryShots` to save the bench, waveforms, patch attempts, camera views, remote drive and switch. The last part spawns a second four-unit layout facing the opposite direction. It exercises independent inputs, wiring, both robots, source loss and removal. Test regular Workshop, Line03, FactoryBlockout and THALOS separately. Keep the existing terminal, filter cycle and lens checks. Require exit code 0 and `Factory test PASSED`.
