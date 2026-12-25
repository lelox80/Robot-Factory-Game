# Storm sky · Unreal 5.9

The sky assets live under `/Game/Kits/Storm`. A level only needs
`M_StormSky` and `T_StormClouds`. Neither references the yard or a level.
Use Unreal's Migrate command to transfer those two assets together.

## Place a sky in a new level

1. Place an engine cube enclosing the playable space. Assign `M_StormSky`.
   The two-sided unlit material samples a direction from the view. Geometry
   UVs and the cube's pivot have no effect on the cloud projection.
2. Disable collision, shadow casting, distance-field lighting, visibility in
   ray tracing and spatial loading. Keep a single sky in the persistent level.
   This trial uses a 490 m side length. For a larger world size the enclosure
   to the reachable bounds or follow the camera with one sky. Test upper
   viewpoints and travel across streaming boundaries in the target world.
3. Adjust **Sky radiance** in a material instance to suit the target fog and
   exposure. The calibrated trial value is 6. The cloud image stays fixed.
   It is a visual background. No live capture is required.
4. Choose the separate `MI_Weathered_Outside` and `MI_Weathered_Inside`
   surface presets in `/Game/Kits/Weathered` for newly authored modules.
   The four `MI_Storm_*` instances are adapters for earlier yard materials.
   In this study their existing ambient parameter increases by a factor
   of 1.20 on selected outdoor surfaces. Light volumes stay unchanged.

## Regenerate the cloud field

`node Tools/StormField.mjs` generates a 4096 × 2048 radiance panorama.
Import as a linear TextureCube with 1024-pixel faces, BC6H HDR compression
and trilinear filtering. The unlit sky material uses the negative of
CameraVectorWS for the lookup and multiplies radiance by the scalar above.
`Tools/StormMap.py` is the isolated THALOS adapter. It knows the existing
actor labels and is unnecessary when placing the sky in other maps.
