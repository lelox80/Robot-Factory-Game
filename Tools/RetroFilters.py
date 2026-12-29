"""Rebuild the optional F1 filters with -run=pythonscript -script=... -AllowCommandletRendering."""
from pathlib import Path

import unreal as u


FILTERS = """
// Camera-mounted prompt, crosshair and radar meshes sit at 19-22 cm.
// Slate draws the F1 menu after this pass.
// The mask and scene still share coordinates here, before either camera lens warps the view.
// Reject hidden glass so walking behind a monitor cannot punch a clear hole through its case.
bool display = abs(Stencil.r - 73.0) < 0.5 &&
               abs(DisplayDepth.r - DepthCm.r) <= max(0.35, 0.002 * DepthCm.r);
if (Preset < 0.5 || DepthCm.r < 24.0 || display)
    return Original.rgb;

const uint inputId = PPI_PostProcessInput0;
float2 uv = GetViewportUV(Parameters);
float2 size = GetSceneTextureViewSize(inputId).xy;
float2 pixel = floor(uv * size);
float3 rgb = Original.rgb;

const int mode = (int)round(Preset);
const float3 luma = float3(0.299, 0.587, 0.114);

// Two 6th-generation looks. Sample on a stable field grid and resolve both fields
// spatially. No time-based flicker, even while the player stands still.
if (mode == 7 || mode == 8)
{
    bool video = (mode == 8);
    float2 grid = max(1.0, round(size * min(1.0, (video ? 480.0 : 540.0) / size.y)));
    float2 pos = floor(uv * grid);
    float2 center = (pos + 0.5) / grid;
    float2 dx = float2(1.0 / grid.x, 0.0);
    float2 dy = float2(0.0, 0.85 / grid.y);
    float3 c = SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center, inputId), inputId), inputId, true).rgb;
    float3 a = SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center - dx, inputId), inputId), inputId, true).rgb;
    float3 b = SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center + dx, inputId), inputId), inputId, true).rgb;
    float3 h = (a + b) * 0.5;
    if (video)
    {
        float field = frac(pos.y * 0.5) * 2.0;
        float3 v = SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center + (field * 2.0 - 1.0) * dy, inputId), inputId), inputId, true).rgb;
        float3 base = lerp(c, v, 0.18);
        float3 signal = lerp(base, h, 0.65) + dot(base - h, luma) * 0.45;
        signal += (a - b) * float3(0.14, 0.0, -0.10);
        signal = lerp(dot(signal, luma).xxx, signal, 0.84);
        return saturate((signal * float3(1.04, 1.02, 0.97) + float3(0.017,0.015,0.024)) * (0.945 + field * 0.11));
    }
    // A soft 540-line render with a small highlight halo, open blacks and warm mids.
    float3 glow = max(h - 0.55, 0.0) * 0.16;
    float3 base = lerp(lerp(c, h, 0.22), rgb, 0.18);
    base = lerp(dot(base,luma).xxx, base, 0.91);
    return saturate(base * float3(1.035,1.005,0.946) + glow + float3(0.013,0.016,0.024));
}

if (mode == 9)
{
    // RGB monitor: pronounced beam spacing, staggered phosphor triads and a dark rim.
    float period = min(300.0, floor(size.y * 0.40));
    float phase = uv.y * period;
    float2 grid = float2(round(period * size.x / size.y), period);
    float2 center = (floor(uv * grid) + 0.5) / max(1.0, grid);
    float3 beam = SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center, inputId), inputId), inputId, true).rgb;
    float stripe = fmod(pixel.x + floor(phase), 3.0);
    float3 mask = lerp(1.09, 0.955, step(0.5, abs(stripe - float3(0,1,2))));
    float2 edge = 2.0 * uv - 1.0;
    float scan = 0.985 - 0.19 * cos(6.2831853 * phase);
    float3 phosphor = lerp(beam, rgb, 0.22) * mask * scan;
    return saturate(phosphor * (1.055 - 0.115 * dot(edge, edge)) + float3(0.005,0.011,0.018));
}

if (mode == 3)
{
    // A soft composite signal. Keep luma detail while smearing chroma horizontally.
    float2 dx = float2(1.0 / 640.0, 0.0);
    float2 a = ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv - dx, inputId), inputId);
    float2 b = ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv + dx, inputId), inputId);
    float3 leftTap = SceneTextureLookup(Parameters, a, inputId, true).rgb;
    float3 rightTap = SceneTextureLookup(Parameters, b, inputId, true).rgb;
    float3 bleed = 0.5 * (leftTap + rightTap);
    float3 soft = lerp(rgb, bleed, 0.62);
    soft += 0.40 * dot(rgb - bleed, luma);
    soft = lerp(dot(soft, luma).xxx, soft, 0.83);
    soft += (rightTap - leftTap) * float3(0.12, 0.0, -0.12);

    // Stable scanlines and fine phosphor grain. Avoid aliasing below 480p.
    float lines = min(240.0, floor(size.y * 0.45));
    float beam = 0.95 - 0.095 * cos(6.2831853 * uv.y * lines);
    float grain = frac(52.982 * frac(dot(pixel, float2(0.06711056, 0.00583715)))) - 0.5;
    float2 edge = 2.0 * uv - 1.0;
    soft = soft * float3(0.98, 1.045, 1.025) + float3(0.005, 0.014, 0.017);
    return saturate(soft * beam * (1.0 - 0.14 * dot(edge, edge)) + 0.029 * grain);
}

if (mode != 1)
{
    // Keep an integer sample lattice in viewport space, even with multiple PIE views.
    float lines = mode == 4 ? 432.0 : mode == 5 ? 360.0 : mode == 6 ? 240.0 : 288.0;
    float2 grid = max(1.0, round(size * min(1.0, lines / size.y)));
    pixel = floor(uv * grid);
    float2 centerUV = ViewportUVToSceneTextureUV((pixel + 0.5) / grid, inputId);
    float2 tap = ClampSceneTextureUV(centerUV, inputId);
    float3 pointColor = SceneTextureLookup(Parameters, tap, inputId, false).rgb;
    if (mode == 4)
    {
        // Retain a little continuous detail at railings, wires and silhouettes.
        rgb = lerp(pointColor, rgb, 0.24);
        rgb = lerp(dot(rgb,luma).xxx, rgb, 0.94);
    }
    else if (mode == 5)
    {
        float3 soft = SceneTextureLookup(Parameters, tap, inputId, true).rgb;
        rgb = lerp(pointColor, soft, 0.35) * float3(1.035, 1.0, 0.952) + float3(0.0,0.004,0.012);
    }
    else rgb = pointColor;
}

// 5 bits per channel with the original 4x4 signed offset pattern.
const float4x4 pattern = float4x4(-4, 0,-3, 1,
                                   2,-2, 3,-1,
                                  -3, 1,-4, 0,
                                   3,-1, 2,-2);
float dither = pattern[int(pixel.y) & 3][int(pixel.x) & 3];
float strength = mode == 4 ? 0.94 : mode == 5 ? 1.45 : mode == 6 ? 1.80 : 1.0;
float3 reduced = floor(saturate(rgb + dither * strength / 255.0) * 255.0 / 8.0) / 31.0;
return mode == 4 ? lerp(reduced, rgb, 0.12) : reduced;
"""


def build_material():
    root = Path(__file__).resolve().parents[1]
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    assert project == root / 'ProductionContinues', 'Use the checkout containing this script'
    assets = u.EditorAssetLibrary
    lib = u.MaterialEditingLibrary
    folder, name = '/Game/Lens', 'M_RetroFilters'
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    mat.set_editor_property('blendable_priority', -100)

    def node(cls, x, y, **props):
        result = lib.create_material_expression(mat, cls, x, y)
        for key, value in props.items():
            result.set_editor_property(key, value)
        return result

    inputs = {
        'Original': node(u.MaterialExpressionSceneTexture, -800, -220,
                         scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0),
        'DepthCm': node(u.MaterialExpressionSceneDepth, -800, 40),
        'DisplayDepth': node(u.MaterialExpressionSceneTexture, -800, 220,
                             scene_texture_id=u.SceneTextureId.PPI_CUSTOM_DEPTH),
        'Stencil': node(u.MaterialExpressionSceneTexture, -800, 420,
                        scene_texture_id=u.SceneTextureId.PPI_CUSTOM_STENCIL),
        'Preset': node(u.MaterialExpressionScalarParameter, -800, 620,
                       parameter_name='RetroPreset', default_value=0.0),
    }
    pins = []
    for label in inputs:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', label)
        pins.append(pin)
    shader = node(u.MaterialExpressionCustom, -400, 0, inputs=pins, code=FILTERS,
                  description='F1 retro filters', output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    for label, src in inputs.items():
        assert lib.connect_material_expressions(src, '', shader, label), label
    assert lib.connect_material_property(shader, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    errors = lib.recompile_material(mat)
    assert not errors, errors
    assert assets.save_loaded_asset(mat, False)
    u.log('RETRO FILTERS READY ' + path)


if __name__ == '__main__':
    build_material()
