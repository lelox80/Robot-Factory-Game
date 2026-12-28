# Horizon · Factory Opening

The checkpoint is viewed from the yard at (-23, -2) facing west, and from the service platform at roughly (-3, 12, 9.7). The boom is centred at (-38, 0). The roadway joins the apron at x = -40 m.

## Rebuild

1. From the repository root, run `python -B AssetKits/Horizon/paint.py` with NumPy and Pillow. The three original colour maps use Umber JPEG quality 84 with 4:4:4 sampling. The needle coverage mask stays lossless.
2. Run `blender -b --factory-startup --python-exit-code 1 -P AssetKits/Horizon/model.py` with Blender 5.3. This writes the eight FBX files, the geometry manifest and the packed Blender scene.
3. Run `Tools/HorizonImport.py` with the UE 5.9 Python commandlet. Verify the saved kit by running the same command with `-VerifyHorizon`. Both runs should log `HORIZON KIT PASSED`.
4. The map owner rebuilds FactoryOpening using the [map authoring guide](../../Docs/FactoryOpening.md). Check the stop plates and warning lamps, the painted curve and the skyline at ground and gallery height.

## Placement

The ridge, road, marker posts and distant district share the world origin. Trees and barrier are reusable local meshes. The packed scene stages one of each tree type. `Tools/OpeningHorizon.py` places the actual stands with the same terrain profile used to create the ridge. Changing the terrain profile requires both mesh and map regeneration. Changing only the tree distribution requires a map rebuild.

`FarFir` uses six crossed triangles per tree. `FarDistrict` has emissive windows and aviation warning lights. Both are background assets with shadows disabled by BuildOpening. Only the perimeter, boom and protective bollards block the player. Keep the existing yard and facade unobstructed.
