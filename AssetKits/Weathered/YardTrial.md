# Gate 03 exterior trial

The four exterior Storm instances use **B Umber** in the editor and at startup. In THALOS, open F1 and use **Night study → Yard finish** (Home). It cycles from B through C Soot, Original, A Lime and back to B. Reset arrival preserves the preview. Restarting restores B. Development launch overrides use `-YardFinish=0` for Original, 1 for A, 2 for B and 3 for C.

The four Storm materials keep their original UVs, shading, cable mask, normals and roughness. The finish command creates one temporary instance per outdoor material for alternatives and restores the authored instances for B. Reapply previews after loading new partition cells. The command leaves interiors, birches, the estate and dedicated accents alone.

- A retains the most light paint between thin, cool deposits.
- B adds brown silt, rusty water and a heavier layer of soil at the bottom of the gate.
- C adds dark carbon deposits under top edges and across the splash zone. Assign `/Game/Kits/Storm/MI_Storm_Paint_Soot` to individual painted parts with the same atlas layout for localized deposits. Keep the sliding gate on B.

Run `Tools/BindYard.py` in the Unreal Python commandlet after the material and texture imports to reproduce the four instance defaults and the separate accent material without saving the level.

Build these three colour plates with `python -B Tools/YardFinishes.py` from the checkout, then run `Tools/YardImport.py` in the Unreal Python commandlet. The generator uses the same tiling and corrosion seeds as LookSurfaces. Keep directional deposits on trim, ribs and the continuous upright ivory tile. Standard paint and paving support quarter turns. Preserve the sign and cable slots. Rebuild the editor module after C++ changes.

In F1, **Graphics → Retro filter** (F) cycles from Off through 15-bit dither, 288p + dither and Composite CRT. End resets this effect without changing the lens or volumetrics. The 288p option samples the rendered view on a coarser grid. It does not lower the scene rendering cost. The unfiltered view has no additional post-process pass.

## Review

Run a rendered THALOS Development session with `-usefixedtimestep -fps=45`. Use one review route per run.

- `-FinishReview` records 16 frames including each finish at the gate and call station, the reset, the parked estate and both front corners.
- In editor game mode, add `-GatePlateReview` to compare three 2048 × 1024 colour atlases on the sliding gate alone. Provide Original.png, Q97.png and Q92.png under Saved/GatePlates. Override the quality labels with `-GateQualityA=97 -GateQualityB=92`. This route loads external samples for review only.
- `-YardFinish=2 -RetroShots` compares the filters from the same spawn, checks the F1 commands and resets the view. To inspect one filter separately, launch with `-RetroFilter=1`, `2` or `3` without a review route.
- Run the standard FactorySmokeTest separately for the affected maps. Check both exit status and the pass marker. Inspect the visible sign, intercom, cable, roofline, grille and wet glass in the rendered captures.

See the [estate kit](../Estate/README.md) for modelling and import. To apply the component override after first import, run `Tools/BindEstate.py` with the THALOS map reserved. The commandlet saves only the car's external actor.
