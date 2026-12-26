# Gate 03 exterior trial

The four exterior Storm instances use **B Umber with JPEG Q84** in the editor and at startup. Open F1 in THALOS and select **Night study → Umber JPEG** (Page Up) to compare Q84 with the original Umber plate. Close F1 to see the same view. From another finish, this command returns to B with Q84.

**Night study → Yard finish** (Home) still cycles from B through C Soot, Original, A Lime and back to B. Reset arrival preserves the preview. Restarting restores B with Q84. Development launch overrides use `-YardFinish=0` for Original, 1 for A, 2 for B with Q84, 3 for C and 4 for B without JPEG.

The four Storm materials keep their original UVs, shading, cable mask, normals and roughness. The finish command creates one temporary instance per outdoor material for alternatives and restores the authored instances for B. Reapply previews after loading new partition cells. The command leaves interiors, birches, the estate and dedicated accents alone.

- A retains the most light paint between thin, cool deposits.
- B adds brown silt, rusty water and a heavier layer of soil at the bottom of the gate.
- C adds dark carbon deposits under top edges and across the splash zone. Assign `/Game/Kits/Storm/MI_Storm_Paint_Soot` to individual painted parts with the same atlas layout for localized deposits. Keep the sliding gate on B.

## Rebuild

1. Generate the three source plates with `python -B Tools/YardFinishes.py` from the checkout. The generator shares the tiling and corrosion seeds with LookSurfaces. Preserve the sign and cable slots. Only trim, ribs and the upright ivory tile carry directional deposits.
2. To regenerate the included Q84 plate, run `./Tools/YardJPEG.ps1 -TurboJpeg $dll` in 64-bit PowerShell 7.2 or later on Windows. Set `$dll` to the absolute path of a trusted x64 libjpeg-turbo library providing tjCompress2. This offline step always starts from T_YardUmber.png. It encodes at quality 84 with 4:4:4 colour, decodes once and retains the result in T_YardUmberQ84.png only for the 28 weathered substrates and the trim and variation bank. The 36 other cells stay intact.
3. Run `Tools/YardImport.py` in the Unreal Python commandlet. Use `-YardQ84Only` to refresh just the new plate. Both B options use the same sRGB, nearest sampling and standard engine texture compression. The game needs no JPEG library or extra shader pass.
4. Run `Tools/BindYard.py` in the commandlet to reproduce the four instance defaults and the separate soot accent without saving the level. Rebuild the editor module after C++ changes.

In F1, **Graphics → Retro filter** (F) cycles from Off through 15-bit dither, 288p + dither and Composite CRT. End resets this effect without changing the lens or volumetrics. The 288p option samples the rendered view on a coarser grid. It does not lower the scene rendering cost. The unfiltered view has no additional post-process pass.

## Review

Run a rendered THALOS Development session with `-usefixedtimestep -fps=45`. Use one review route per run.

- `-FinishReview` records 22 frames including the menu, each finish at the gate and call station, both Umber details, the parked estate and both front corners. Check Finish-2 against Finish-4. Page Up, Enter, the Home cycle and the return to authored materials are tested.
- In editor game mode, add `-GatePlateReview` to compare three 2048 × 1024 colour atlases on the sliding gate alone. Provide Original.png, Q97.png and Q92.png under Saved/GatePlates. Override the quality labels with `-GateQualityA=97 -GateQualityB=92`. This route loads external samples for review only.
- `-YardFinish=2 -RetroShots` compares the filters from the same spawn, checks the F1 commands and resets the view. To inspect one filter separately, launch with `-RetroFilter=1`, `2` or `3` without a review route.
- Run the standard FactorySmokeTest separately for the affected maps. Check both exit status and the pass marker. Inspect the visible sign, intercom, cable, roofline, grille and wet glass in the rendered captures.

See the [estate kit](../Estate/README.md) for modelling and import. To apply the component override after first import, run `Tools/BindEstate.py` with the THALOS map reserved. The commandlet saves only the car's external actor.
