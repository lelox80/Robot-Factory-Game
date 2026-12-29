# THALOS One art direction

**Gate 03 exterior finish approved on 27 December 2026.** The director chose B · Umber (Umbra) with JPEG quality 84 and 4:4:4 sampling for the weathered gate and yard surfaces. Use the in-game gate as the reference for this finish. The rest of the factory still needs its own review.

## Gate 03 working brief

- Give the industrial shapes a PS1 influence through low polygon counts and clear, faceted silhouettes. Use subtly visible texels on nearby painted metal and concrete. Keep the default image at full resolution.
- Keep the approach cold and unwelcoming. Pair modern volumetric fog, fine rain and selective lighting with earthy surfaces. Show years of neglect through localized corrosion, chipped paint and runoff. The factory still operates. Preserve the cleaner prologue as a separate reference until the director decides how much wear belongs in each period.
- Keep the damp brown grime, rust and worn paint visible at arm's length. Keep the unpowered intercom dark and its yellow cable legible. Reserve C · Soot for future individual accents. The approved treatment is baked into the texture. Keep the comparison controls and alternative finishes in the art trial.
- The director approved the 165 autumn birches and the red estate with the corrected front lamps. The birches use a two-sided masked material. The newly arrived car has its own paint and glass. Keep both kits independent of the yard finish when updating the storm materials.
- The director chose **PS1 Balanced 432p** as the provisional startup filter on 29 December 2026. Preserve native monitor text. In a development build open F1 → Graphics → Retro filter. F cycles forward and Shift + F steps back. Page Up / Page Down switch live with the menu closed. End removes the effect without changing the lens. Overrides last for the current session only. See [Retro playtest](../WorkshopTerminal.md#retro-playtest).

## Workshop instruments · playtest

The director asked for physical controls and displays reserved for information that needs a screen. The oscilloscope carries two traces and a graticule. The other two tubes carry camera pictures. Stamped scales, moving needles, recessed switches, mechanical doors, patch leads and pilot lamps communicate the rest. The line terminal keeps its dedicated message and machine interface.

Keep the metalwork broad and the mechanical silhouettes simple. The enamel samples a 64 px steel tile from the terminal atlas after its Q54 4:4:4 JPEG pass. Give the painted markings and amber handles enough contrast to read in PS1 Balanced. Rebuild the lit finish with `Tools/BuildBenchEnamel.py`. Check it from the aisle and from an oblique angle under the bench lights.

The robot camera uses `Tools/RobotOptics.py` for a 360-line amber sensor, six-bit shading, fine scan lines and a clipped viewfinder. Keep the operator's lens setting on return. During control, limit the amber viewfinder to three readable object labels with open corners. Keep the exit key visible. A hit on a CCTV camera produces a brief arc, then a swinging head on a slack cable. Director review of both views is pending.

## Rebuilding the gate materials

The three Storm instances for Yard, Paving and Water override `Yard albedo` with `T_GateUmberQ84`. Keep the parent defaults on Chalk. Of 128 atlas cells, 86 use the weathered finish and 42 retain the original artwork. Keep the six cells previously shared with the old birches unchanged to preserve the approved fence, approach, markings and planters.

1. Run `pwsh -File Tools/GateAtlas.ps1` from the repository root. This combines the approved Q84 source and the shared Chalk cells in the project's Saved directory.
2. Run `UnrealEditor-Cmd.exe "<absolute path to ProductionContinues.uproject>" -run=pythonscript -script="<absolute path to Tools/ImportGateFinish.py>" -unattended -nullrhi` with Unreal Engine 5.9.
3. Run the same command again with `-VerifyGateFinish` and check for `GATE FINISH PASSED`. Check the gate from the player start in THALOS and compare it with the approved capture in the private wiki.

## Report to the director

- **First sample.** Before building a set, show one representative asset, material, character or room at gameplay scale. State the visual choice being made and the relevant reference.
- **During production.** Report at each meaningful visual checkpoint and at least once per substantial art work session. Combine minor adjustments into one short visual update. Include art direction affected by lighting, camera, environment, animation, VFX or UI, regardless of which department implements it. Send changes only, never timed updates.
- **When uncertain.** Pause the dependent choice before it spreads. Show a genuine in-engine screenshot or a clearly labeled Blender render, state what is unclear and give two or three distinct, feasible options with a recommendation. Match camera, lighting and scale for comparisons unless they are the variable. Use labeled alternatives if a capture is unavailable, state the gap and request a decision. Continue independent work. Never pass a mock-up off as gameplay.
- **Before acceptance.** Show the integrated result in Unreal from the player's viewpoint. Compare it with the agreed reference. Include a detail or motion clip only when it helps judge the change. Verify silhouette, scale, texture density, palette, materials, lighting, animation and readability as relevant. Recheck after feedback.

Send captures directly in the current conversation. Use Studio HQ Review for the decision, attaching an existing private HTTPS link only when authorized. Never expose local files publicly to manufacture a link. Explain what changed, what to look at and which choice is needed. The director decides. No silent defaults.

## Style record

The Wiki Curator keeps the canonical record under Art Direction on the private game wiki. Save each approved decision with its scope, reference or capture, acceptance date, exceptions and any technique that reproduces the look. Keep rejected directions separate. Before related work, retrieve the relevant approved examples and reproduce their treatment. Flag conflicts or drift early. Avoid repeatedly asking about established choices.

For the first shared brief, cover shape language and scale, surfaces and texture sampling, color, lighting, camera, animation and any intentionally different treatments. Leave values open until the director decides. Choose an approved in-game reference before expanding a visual direction across the factory.
