# Last Bus

Two original printed faces for the timekeeper window. The note ties the halted clock and the missed call to the evacuation. The names on this playtest prop are provisional.

Run `python AssetKits/LastBus/bake.py` with Pillow, Courier New Bold and Segoe Print installed on Windows. The source stores the note as editable lines and a deterministic paper treatment. Keep the 5:6 paper and 2:1 radio dial proportions. Each PNG includes one 4:4:4 JPEG pass at quality 84. Fonts are not distributed.

Run `Tools/ImportLastBus.py` in the matching Unreal project with `-AllowCommandletRendering`. Verify with `-VerifyLastBus` in a separate process. The importer saves under `/Game/Kits/LastBus`. The paper on the partition and the inspection view use the same print. The face meshes, portable receiver and controls live in `Tools/OpeningBreak.py`.

The optional broadcast is an original Sound instrumental edited into a filtered mono loop. The recording, continuation data and the local audio package stay private. See the [level notes](../../Docs/FactoryOpening.md) for the optional import and audio test.
