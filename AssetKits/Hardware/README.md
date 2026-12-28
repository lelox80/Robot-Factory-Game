# Hardware

The electrical annex and blocked personnel door share three opaque finishes. Jamb is painted frame steel (128 px), Leaf is the weathered door panel (256 px), and Lever is worn nickel (64 px). Each texture is square. The print treatment includes one JPEG quality 84 pass with 4:4:4 sampling before the PNG export.

Rebuild from the repository root with `python -B AssetKits/Hardware/bake.py` using NumPy, Pillow and the shared Weathered kit. Run `Tools/ImportHardware.py` through the Unreal Python commandlet with `-AllowCommandletRendering`. A separate process with `-VerifyHardware` checks the saved dimensions, filter settings and instanced material inputs. Expect `HARDWARE IMPORT PASSED` and `HARDWARE VERIFY PASSED`.

The door assemblies live in `Tools/OpeningAnnex.py` and `Tools/OpeningBreak.py`. Keep the collision leaf and all moving trim attached to FuseHinge. Only the handle and its collar move with InnerPivot. After rebuilding the map, run the [opening checks](../../Docs/FactoryOpening.md) including `-OpeningAccessTest`.
