# Workshop service wing

This is a Workshop playtest. The door occupies the passage from the pump corridor into the test hall. From the hall, go through the lit opening in the west wall to find the side room. The failed unit and its reader face the tool bench and the two grilles. This room is for the player, outside the patrol mesh. Guard trials use the existing hall navigation.

Press **F1** and release it before choosing the shortcut. **F1 → Backspace** resets the door, reader, tool and covers along with the Systems benches. Leave active interactions first.

## D · Security door

Tap **E** or **left click** to grab the lever and swing the door fully open or closed. Hold either input to keep a hand on the lever. Walk forward with **W** to ease it open or back up with **S** to draw it shut. Stop walking to pause, or let go to leave a gap. Stand clear of the swing. Hold the **right mouse button** at the closed door to look through the keyhole and move the mouse to look around.

On the test hall side, stand about a step and a half back. **B** puts the rolling tool cabinet against a closed door or pulls it away. The worker steps up to the rail, braces with both hands and side-steps with the cart. After pulling it back the worker returns within reach of the latch. The cart holds against two additional blows. Clearing it after three blows can release a damaged door. **F1 → D** repairs the door.

## F10 · Steel cabinet

A tall locker covers most of the same doorway, leaving the lever visible. Press **B** near the door to step around the case, brace a shoulder and push it clear. Press **B** again with the door closed to take the opposite side and push it back. You can also aim at the case itself and use **E** or **left click**. The worker steps back into reach of the latch when finished. **F1 → D** brings back the wheeled cart.

## A · Barricade and breach drill

The drill sets up the cart and sends the guard towards you. Hold the right mouse button early to see it coming. The guard strikes five times before getting through. Unbraced doors fail on the third blow. Each impact advances visible damage. The drill uses the same reach and impact handling as investigation and pursuit. Normal patrols can use unbarred doors. The drill leaves the peaceful setting unchanged.

## S · Memory recovery

1. Aim at the orange latch on the head and press **E** or **left click**. The worker releases the catch, draws the cartridge out and takes it. **R** cancels a hand action.
2. Walk to the separate optical reader to the right of the unit. A curved 4:3 tube sits on a separate playback deck. Aim below its screen at the right slot and use **E** or **left click** again. The card must be seated before playback.
3. Press the physical **PLAY** control on the left. The short staged view from the failed unit ends in a fall. Replay uses the same 48 camera frames. It has no connection to the live robot or the control console.

## W · Ventilation tools

Take the screwdriver from the lit workbench with **E** or **left click**. Hold either input on a cover to release its four screws. Releasing early keeps progress. The grille slides aside.

- Upper opening — stand at the striped lip, tap **Space** to grab it, then tap **Space** four more times once the hands catch. **C** lets go before the final pull. Crawl along the duct, turn left and descend the slope. Unscrew the other cover from inside.
- Lower opening — hold **C** to crawl in. Follow the duct uphill to return through the high opening. Keep moving past the edge to drop to the floor. Tap **C** in the clear to stand up.

The ordinary Workshop crawl moves at 80 cm/s. Hold either **Shift** while moving to crawl at 140 cm/s without standing up or spending sprint stamina. The faster cloth sounds carry up to seven metres to a guard at normal alertness. Holding Shift while stationary is quiet.

## Test entry points

Append `-CabinetStart`, `-DoorStart`, `-MemoryStart` or `-DuctStart` to a Workshop game launch. On the existing Workshop smoke command use one of `-DoorTest`, `-AccessTest`, `-MemoryTest` or `-DuctTest` at a fixed 45 Hz with rendering. Add `-FactoryShots` to inspect key moments. Check both the exit code and the Factory test PASSED marker.
