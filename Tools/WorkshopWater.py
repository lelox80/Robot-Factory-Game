"""Cookable water for the test hall. Run with -run=pythonscript -AllowCommandletRendering."""
from pathlib import Path
import unreal as u


FILM = """
// A film of silt with broken crust around the walls. Lock the texture to a
// coarse grid in the pool and move only the glints and a faint surface drift.
struct SiltNoise {
    float hash(float2 p) {
        float3 v = frac(float3(p.xyx) * float3(.1031,.1030,.0973));
        v += dot(v,v.yzx + 33.33);
        return frac((v.x+v.y)*v.z);
    }
    float grain(float2 p) {
        float2 i = floor(p);
        float2 f = frac(p);
        f = f*f*(3.-2.*f);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
    }
};
SiltNoise mud;
float2 p = floor(Tex * 32.) / 32.;
float t = Seconds * .24;
float2 q = p + float2(.017*sin(p.y*2.+t),.024*cos(t*.76+p.x*3.));
float bed = mud.grain(q * 1.7 + 4.8);
float bloom = mud.grain(q * 3.9 + bed*2.7);
float grit = mud.grain(q * 12.5);
float ragged = mud.hash(p * 32.);
float shore = min(2.5-abs(p.x),4.-abs(p.y));
float rim = 1.-smoothstep(.0,.8,shore);
float crust = .47*bed + .32*bloom + .15*grit + .06*ragged + .38*rim;
float3 pond = lerp(float3(.012,.017,.011),float3(.058,.058,.025),floor(bed*4.)*.25);
float ridge = smoothstep(.605,.626,crust)*(1.-smoothstep(.626,.652,crust));
float3 sludge = lerp(float3(.060,.049,.015),float3(.138,.126,.040),floor(4.*grit)*.25);
float3 scum = lerp(pond,sludge,smoothstep(.57,.666,crust));
scum += (ridge * (.25+.75*grit)+step(.96,ragged)*step(.57,crust)) * float3(.115,.087,.033);
float wave = sin(27.*p.x + 5.*bloom + t) + sin(15.*p.x - p.y*4. - t*.71);
float streak = smoothstep(1.25,1.87,wave) * (1.-smoothstep(.49,.65,crust));
return scum + float3(.041,.051,.041) * streak;
"""

DEPTH = """
const uint id = PPI_PostProcessInput0;
float2 uv = GetViewportUV(Parameters);
float depth = max(0., DistanceCm.r - 60.);
float2 eddy = sin(uv.yx * float2(23.,17.) + Seconds * float2(.84,-.61) + uv.xy * 5.);
float2 bent = saturate(uv + eddy * float2(.0016,.001) * saturate(depth / 320.));
float3 color = SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(bent,id),id),id,true).rgb;
float3 extinction = exp2(-depth * float3(.00255,.00215,.0048));
float3 murk = lerp(float3(.053,.060,.036),float3(.199,.198,.112),1.-uv.y);
float silt = saturate(depth/260.);
float3 suspended = lerp(color, color*float3(1.,.94,.62),.65*silt);
return lerp(murk, suspended, extinction);
"""

lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary


def build(under):
    name = 'M_Submerged' if under else 'M_PumpWater'
    folder = '/Game/Lens'
    path = folder + '/' + name
    if assets.does_asset_exist(path):
        material = assets.load_asset(path)
        if not isinstance(material, u.Material):
            raise RuntimeError('Unexpected asset at ' + path)
        lib.delete_all_material_expressions(material)
    else:
        material = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())

    def node(kind, y, **settings):
        result = lib.create_material_expression(material, kind, -820, y)
        for key, value in settings.items():
            result.set_editor_property(key, value)
        return result

    inputs = {'Seconds': node(u.MaterialExpressionTime, -200)}
    if under:
        material.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
        material.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
        material.set_editor_property('blendable_priority', 4)
        inputs['Scene'] = node(u.MaterialExpressionSceneTexture, 0,
                               scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
        inputs['DistanceCm'] = node(u.MaterialExpressionSceneTexture, 260,
                                    scene_texture_id=u.SceneTextureId.PPI_SCENE_DEPTH)
    else:
        material.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property('two_sided', True)
        inputs['Tex'] = node(u.MaterialExpressionTextureCoordinate, 0)
        opacity = node(u.MaterialExpressionConstant, 260, r=.83)
        if not lib.connect_material_property(opacity, '', u.MaterialProperty.MP_OPACITY):
            raise RuntimeError('Missing opacity')

    pins = []
    for key in inputs:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', key)
        pins.append(pin)
    shader = lib.create_material_expression(material, u.MaterialExpressionCustom, -400, 0)
    shader.set_editor_property('inputs', pins)
    shader.set_editor_property('code', DEPTH if under else FILM)
    shader.set_editor_property('description', name)
    shader.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
    for key, expression in inputs.items():
        if not lib.connect_material_expressions(expression, '', shader, key):
            raise RuntimeError(key)
    if not lib.connect_material_property(shader, '', u.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError('Missing output')
    errors = lib.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(str(errors))
    u.log('WATER READY ' + path)


if __name__ == '__main__':
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    if project != Path(__file__).resolve().parents[1] / 'ProductionContinues':
        raise RuntimeError('Run within this checkout')
    build(False)
    build(True)
