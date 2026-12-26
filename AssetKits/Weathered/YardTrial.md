# Gate 03 exterior trial

This trial keeps the existing weathering as the default. In THALOS, open F1 and use **Night study → Yard finish** (Home). It cycles through Original, A Lime, B Umber and C Soot. Close F1 to see the result. Reset arrival preserves the chosen finish. Restarting clears it. Pass `-YardFinish=2` to open directly on Umber in a Development game.

The four Storm materials keep their original UVs, shading, cable mask, normals and roughness. The finish command creates one temporary instance per outdoor material and switches the loaded components for this preview. It does not update every frame. Reapply after loading new partition cells. It does not change interior materials or the estate.

- A retains the most light paint between thin, cool deposits.
- B adds brown silt, rusty water and a heavier layer of soil at the bottom of the gate.
- C adds dark carbon deposits under top edges and across the splash zone.

Build these three colour plates with `python -B Tools/YardFinishes.py` from the checkout, then run `Tools/YardImport.py` in the Unreal Python commandlet. The generator uses the same tiling and corrosion seeds as LookSurfaces. Keep directional deposits on trim, ribs and the continuous upright ivory tile. Standard paint and paving support quarter turns. Preserve the sign and cable slots. Rebuild the editor module after C++ changes.

In F1, **Graphics → Retro filter** (F) cycles from Off through 15-bit dither, 288p + dither and Composite CRT. End resets this effect without changing the lens or volumetrics. The 288p option samples the rendered view on a coarser grid. It does not lower the scene rendering cost. The unfiltered view has no additional post-process pass.

## Review

Run a rendered THALOS Development session with `-usefixedtimestep -fps=45`. Use one review route per run.

- `-FinishReview` records 14 frames including each finish at the gate and call station, the reset, and both sides of the parked estate.
- `-YardFinish=2 -RetroShots` compares the filters from the same spawn, checks the F1 commands and resets the view. To inspect one filter separately, launch with `-RetroFilter=1`, `2` or `3` without a review route.
- Run the standard FactorySmokeTest separately for the affected maps. Check both exit status and the pass marker. Inspect the visible sign, intercom, cable, roofline, grille and wet glass in the rendered captures.

See the [estate kit](../Estate/README.md) for modelling and import. To apply the component override after first import, run `Tools/BindEstate.py` with the THALOS map reserved. The commandlet saves only the car's external actor.
