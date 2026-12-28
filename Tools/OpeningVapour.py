"""UE 5.9 Python commandlet for the gate vapour. -VerifyVapour reads only.

Use a separate dynamic material instance on each camera-facing plane.
Density is the opacity envelope (0..1). Phase offsets the internal currents.
"""
from pathlib import Path
import unreal as u

assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == Path(__file__).resolve().parents[1]
folder, name = '/Game/Kits/Entry', 'M_Vapour'
path = folder + '/' + name
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
mp = u.MaterialProperty
verify = '-verifyvapour' in u.SystemLibrary.get_command_line().lower()

# Three octaves of value noise. Evaluate all four lattice corners together.
# Rotate the lattice between octaves and carry a little of the low-frequency
# displacement forward. The undistorted outer fade always masks the quad.
opacity = """
float2 q = 2.0 * SheetUV - 1.0;
float radius2 = dot(q, q);
float2 p = q * float2(2.07, 1.88) + float2(3.13, 8.42);
p += float2(2.31, -1.73) * OffsetSeed;
float2 current = float2(0.083, 0.235) * FlowClock;
float vapour = 0.0;
float gain = 0.56;
[unroll] for (int i = 0; i < 3; ++i)
{
    float2 pos = p + current;
    float2 cell = floor(pos);
    float2 f = frac(pos);
    f = f * f * (3.0 - 2.0 * f);
    float4 corners = cell.xxyy + float4(0.0, 1.0, 0.0, 1.0);
    float4 k = frac(corners * float4(0.1031, 0.1031, 0.11369, 0.11369));
    k = (k + 21.17) * k;
    float4 v = frac(k.xyxy * (k.zzww + 0.719));
    float2 rows = lerp(v.xz, v.yw, f.x);
    float n = lerp(rows.x, rows.y, f.y);
    vapour += gain * n;
    gain *= 0.52;
    p = float2(1.61*p.x - 1.17*p.y, 1.17*p.x + 1.61*p.y)
        + float2(3.51 + n * 0.63, 1.79 - n * 0.49);
    current *= float2(-1.36, 1.47);
}
float edge = 1.0 - smoothstep(0.16, 0.977, radius2);
float body = smoothstep(0.14, 0.72, vapour - 0.20 * radius2);
float contact = saturate((SceneCM - EyeCM) / 32.0);
return 0.60 * saturate(Amount) * edge * body * contact;
"""


def build():
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
        assert isinstance(mat, u.Material), path
        mat.modify()
        lib.delete_all_material_expressions(mat)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    assert mat, path
    mat.set_editor_properties(dict(blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
                                   shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True))
    lib.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, True)

    def node(cls, x, y, **settings):
        result = lib.create_material_expression(mat, cls, x, y)
        for key, value in settings.items():
            result.set_editor_property(key, value)
        return result

    inputs = {
        'SheetUV': node(u.MaterialExpressionTextureCoordinate, -900, -145),
        'Amount': node(u.MaterialExpressionScalarParameter, -900, 0,
                       parameter_name='Density', default_value=.65),
        'OffsetSeed': node(u.MaterialExpressionScalarParameter, -900, 158,
                           parameter_name='Phase', default_value=0.),
        'FlowClock': node(u.MaterialExpressionTime, -900, 314),
        'SceneCM': node(u.MaterialExpressionSceneDepth, -900, 455),
        'EyeCM': node(u.MaterialExpressionPixelDepth, -900, 600),
    }
    pins = []
    for label in inputs:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', label)
        pins.append(pin)
    cloud = node(u.MaterialExpressionCustom, -445, 15, description='Rolling cold vapour',
                 inputs=pins, code=opacity, output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
    for label, src in inputs.items():
        assert lib.connect_material_expressions(src, '', cloud, label), label
    colour = node(u.MaterialExpressionConstant3Vector, -445, -222,
                  constant=u.LinearColor(.225, .329, .411, 1.))
    assert lib.connect_material_property(colour, '', mp.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(cloud, '', mp.MP_OPACITY)
    if '-nullrhi' not in u.SystemLibrary.get_command_line().lower():
        errors = lib.recompile_material(mat)
        assert not errors, errors
    assert assets.save_loaded_asset(mat, False), path


if not verify:
    build()
material = assets.load_asset(path)
assert isinstance(material, u.Material), path
assert material.get_editor_property('blend_mode') == u.BlendMode.BLEND_TRANSLUCENT
assert material.get_editor_property('shading_model') == u.MaterialShadingModel.MSM_UNLIT
assert material.get_editor_property('two_sided')
assert lib.get_material_property_input_node(material, mp.MP_EMISSIVE_COLOR)
cloud = lib.get_material_property_input_node(material, mp.MP_OPACITY)
assert isinstance(cloud, u.MaterialExpressionCustom)
assert len(cloud.get_editor_property('inputs')) == 6
u.log('OPENING VAPOUR PASSED ' + path + ' Density, Phase')
