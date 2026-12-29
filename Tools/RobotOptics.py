"""Rebuild the teleoperation camera with -run=pythonscript -script=... -AllowCommandletRendering."""
from pathlib import Path

import unreal as u


OPTICS = """
// Resolve a fixed CCD lattice inside this viewport, including in a shared PIE buffer.
const uint inputId = PPI_PostProcessInput0;
const float3 response = float3(0.38, 0.51, 0.11);
float2 uv = GetViewportUV(Parameters);
float2 size = max(1.0, GetSceneTextureViewSize(inputId).xy);
float2 grid = max(1.0, round(size * min(1.0, 360.0 / size.y)));
float2 cell = floor(uv * grid);
float2 center = (cell + 0.5) / grid;
float2 dx = float2(1.0 / grid.x, 0.0);
float2 dy = float2(0.0, 1.0 / grid.y);
float c = dot(response, SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center, inputId), inputId), inputId, true).rgb);
float l = dot(response, SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center - dx, inputId), inputId), inputId, true).rgb);
float r = dot(response, SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center + dx, inputId), inputId), inputId, true).rgb);
float t = dot(response, SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center - dy, inputId), inputId), inputId, true).rgb);
float b = dot(response, SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(center + dy, inputId), inputId), inputId, true).rgb);

// Keep a little native detail on thin cables. Limit the edge response beside lamps.
float surround = (l + r + t + b) * 0.25;
float detail = clamp((c - surround) * 0.42, -0.024, 0.035);
float y = saturate(lerp(c, dot(response, Original.rgb), 0.18) + detail);
float signal = 1.74 * y / (0.80 + y);

// Six-bit converter with fixed ordered thresholds. Lock the raster to whole output
// rows so a stationary picture cannot shimmer at non-integer viewport scales.
const float4x4 bayer = float4x4(0, 8, 2,10,
                              12, 4,14, 6,
                               3,11, 1, 9,
                              15, 7,13, 5);
float threshold = (bayer[int(cell.y) & 3][int(cell.x) & 3] + 0.5) / 16.0;
signal = lerp(signal, floor(signal * 63.0 + threshold) / 63.0, 0.82);
float period = max(2.0, round(size.y / 360.0));
float scan = 0.985 - 0.055 * cos(6.2831853 * floor(uv.y * size.y) / period);

// The housing and etched glass share a 360-unit height at every aspect ratio.
// Bevel the four corners without distorting the view or cropping the sides.
float unit = 360.0 / size.y;
float2 p = abs(uv - 0.5) * size * unit;
float2 margin = 0.5 * size * unit - p;
float2 radial = uv * 2.0 - 1.0;
float gate = min(min(margin.x, margin.y), (margin.x + margin.y - 20.0) * 0.707107);
signal *= (1.0 - 0.085 * dot(radial, radial)) * smoothstep(0.5, 4.5, gate);

// Broken chamfered frame, paired side scales and a fine open registration cross.
float2 inset = margin - 14.0;
float bevel = min(min(inset.x, inset.y), (inset.x + inset.y - 8.0) * 0.707107);
float bracket = max(abs(bevel) - 0.82, max(inset.x, inset.y) - 30.0);
float tick = min(round(p.y / 11.0), 2.0);
float lengthX = tick < 0.5 ? 13.0 : 6.0;
float scaleMark = max(abs(p.y - tick * 11.0) - 0.52, abs(margin.x - 14.0 - lengthX * 0.5) - lengthX * 0.5);
float rim = min(bracket, scaleMark);
float crossMark = max(min(p.x, p.y) - 0.40, abs(max(p.x, p.y) - 6.0) - 2.5);
float aa = 0.5 * unit;
float frame = 1.0 - smoothstep(-aa, aa, rim);
float centerMark = 1.0 - smoothstep(-aa, aa, crossMark);
float backing = 1.0 - smoothstep(0.65 - aa, 0.65 + aa, min(rim, crossMark));
signal *= 1.0 - backing * 0.52;
signal = lerp(signal, 0.89, max(0.87 * frame, 0.67 * centerMark));

// Amber phosphor tends towards pale straw only at the hottest points.
signal = min(0.98, signal * scan);
float3 amber = lerp(float3(1.0, 0.67, 0.285), float3(1.0, 0.87, 0.59), signal * signal);
return float3(0.011, 0.009, 0.006) + signal * amber;
"""


def build_material():
    root = Path(__file__).resolve().parents[1]
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    if project != root / 'ProductionContinues':
        raise RuntimeError('Use the checkout containing this script')
    assets = u.EditorAssetLibrary
    lib = u.MaterialEditingLibrary
    folder, name = '/Game/Lens', 'M_RobotOptics'
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
        if not isinstance(mat, u.Material):
            raise RuntimeError('Expected a material at ' + path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    mat.set_editor_property('blendable_priority', 100)

    scene = lib.create_material_expression(mat, u.MaterialExpressionSceneTexture, -800, 0)
    scene.set_editor_property('scene_texture_id', u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    pin = u.CustomInput()
    pin.set_editor_property('input_name', 'Original')
    shader = lib.create_material_expression(mat, u.MaterialExpressionCustom, -400, 0)
    shader.set_editor_property('inputs', [pin])
    shader.set_editor_property('code', OPTICS)
    shader.set_editor_property('description', 'Teleoperation amber CCD')
    shader.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
    if not lib.connect_material_expressions(scene, '', shader, 'Original'):
        raise RuntimeError('Missing post-process input')
    if not lib.connect_material_property(shader, '', u.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError('Missing emissive output')
    errors = lib.recompile_material(mat)
    if errors:
        raise RuntimeError(str(errors))
    if not assets.save_loaded_asset(mat, False):
        raise RuntimeError('Failed to save ' + path)
    u.log('ROBOT OPTICS READY ' + path)


if __name__ == '__main__':
    build_material()
