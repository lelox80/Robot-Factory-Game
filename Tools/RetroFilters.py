"""Rebuild the optional F1 filters with -run=pythonscript -script=... -AllowCommandletRendering."""
from pathlib import Path

import unreal as u


FILTERS = """
// Camera-mounted prompt, crosshair and radar meshes sit at 19-22 cm.
// Slate draws the F1 menu after this pass.
if (Preset < 0.5 || DepthCm.r < 24.0)
    return Original.rgb;

const uint inputId = PPI_PostProcessInput0;
float2 uv = GetViewportUV(Parameters);
float2 size = GetSceneTextureViewSize(inputId).xy;
float2 pixel = floor(uv * size);
float3 rgb = Original.rgb;

if (Preset > 2.5)
{
    // A soft composite signal. Keep luma detail while smearing chroma horizontally.
    float2 dx = float2(1.0 / 640.0, 0.0);
    float2 a = ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv - dx, inputId), inputId);
    float2 b = ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv + dx, inputId), inputId);
    float3 leftTap = SceneTextureLookup(Parameters, a, inputId, true).rgb;
    float3 rightTap = SceneTextureLookup(Parameters, b, inputId, true).rgb;
    float3 bleed = 0.5 * (leftTap + rightTap);
    float3 luma = float3(0.299, 0.587, 0.114);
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

if (Preset > 1.5)
{
    // Snap to a 288-line grid in viewport space, preserving aspect ratio in PIE too.
    float2 grid = round(size * min(1.0, 288.0 / size.y));
    pixel = floor(uv * grid);
    float2 centerUV = ViewportUVToSceneTextureUV((pixel + 0.5) / grid, inputId);
    rgb = SceneTextureLookup(Parameters, ClampSceneTextureUV(centerUV, inputId), inputId, false).rgb;
}

// 5 bits per channel with the original 4x4 signed offset pattern.
const float4x4 pattern = float4x4(-4, 0,-3, 1,
                                   2,-2, 3,-1,
                                  -3, 1,-4, 0,
                                   3,-1, 2,-2);
float dither = pattern[int(pixel.y) & 3][int(pixel.x) & 3];
return floor(saturate(rgb + dither / 255.0) * 255.0 / 8.0) / 31.0;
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
    mat.set_editor_property('blendable_priority', 100)

    def node(cls, x, y, **props):
        result = lib.create_material_expression(mat, cls, x, y)
        for key, value in props.items():
            result.set_editor_property(key, value)
        return result

    inputs = {
        'Original': node(u.MaterialExpressionSceneTexture, -800, -220,
                         scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0),
        'DepthCm': node(u.MaterialExpressionSceneDepth, -800, 40),
        'Preset': node(u.MaterialExpressionScalarParameter, -800, 240,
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
