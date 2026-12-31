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
float3 ray = -Parameters.CameraVector;
float3 eye = DFHackToFloat(ResolvedView.WorldCameraOrigin);
float depth = DistanceCm.r / max(.3, dot(ray,ResolvedView.ViewForward));
// The translucent skin does not write depth. Stop at it when looking up
// so the air pocket and the lamps above it stay legible from below.
if (ray.z > .001) depth = min(depth, max(0., WaterZ-eye.z) / ray.z);
depth = clamp(depth - 32., 0., 1600.);
float2 eddy = sin(uv.yx * float2(23.,17.) + Seconds * float2(.84,-.61) + uv.xy * 5.);
float2 bent = saturate(uv + eddy * float2(.0018,.0014) * saturate(depth / 270.));
float3 color = SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(bent,id),id),id,true).rgb;

// Two drifting sediment layers in world space. Accumulate the scatter along
// the view ray inside the offset cone of the player's hand lamp.
float3 nearP = eye + ray * min(85.,depth*.42);
float3 farP = eye + ray * min(355.,depth*.71);
float cloud = sin(dot(nearP,float3(.016,.029,.012)) + Seconds*.25)
            * cos(nearP.z*.037 + farP.x*.009 - Seconds*.14);
float veil = sin(dot(farP,float3(.012,-.018,.027)) - Seconds*.13);
float density = 1. + .14*cloud + .12*veil;
float3 transmission = exp2(-depth * density * float3(.0047,.00415,.0076));
float upper = saturate(.40 + .52*ray.z + .0009*(eye.z-WaterZ+215.));
float3 murk = lerp(float3(.052,.065,.037),float3(.227,.229,.129),upper);
float3 scene = lerp(murk*density, color, transmission);
if (LampOn > .5)
{
    float3 grip = 10.*ResolvedView.ViewForward + 25.*ResolvedView.ViewRight - 19.*ResolvedView.ViewUp;
    float3 aim = normalize(465.*ResolvedView.ViewForward-grip);
    float beam = 0.;
    [unroll] for (int i=0; i<5; ++i)
    {
        float s = 58. + 19.*i*(i+1);
        float3 v = s*ray-grip;
        float cone = smoothstep(.929,.994,dot(normalize(v),aim));
        beam += cone * saturate((depth-s+70.)/95.) * (1.-.145*i);
    }
    scene += beam * density * float3(.041,.040,.021);
}
return scene;
"""

FLECKS = """
// UVs are constant per facet. U distinguishes spray from suspended material,
// V varies from dark flakes to small reflective grains.
float3 col = lerp(float3(.010,.012,.006),float3(.28,.275,.13),Tex.y*Tex.y);
if (Tex.x > .5) return lerp(float3(.18,.23,.153),float3(.72,.80,.62),Tex.y);
float3 toGrain = -Parameters.CameraVector * length(Parameters.WorldPosition_CamRelative.xyz) - Grip.xyz;
float glow = smoothstep(.929,.994,dot(normalize(toGrain),Beam.xyz));
return col + glow * Tex.y * float3(1.3,1.15,.62);
"""

FADE = """
float d = length(Parameters.WorldPosition_CamRelative.xyz);
float nearFade = smoothstep(13.,42.,d);
return nearFade * (Tex.x > .5 ? .68 : .63*(1.-smoothstep(290.,550.,d)));
"""

VISION = """
// Water refraction follows a broken sheet, then individual rivulets with
// staggered speeds. Air stress narrows the periphery, preserving central aim.
const uint id = PPI_PostProcessInput0;
float2 uv = GetViewportUV(Parameters);
float2 screen = GetSceneTextureViewSize(id).xy;
float aspect = screen.x / max(1., screen.y);
float2 shift = 0.;
float rim = 0.;
if (Runoff > .001) {
    float x = uv.x * aspect;
    float t = 1.-Runoff;
    float sheet = t*4.4 - .40 + .105*sin(x*17.) + .041*cos(x*61.);
    float edge = uv.y - sheet;
    float flow = smoothstep(-.12,.025,edge) * (1.-smoothstep(.26,.41,t));
    shift.y += .017*flow*sin(uv.y*13.-t*22.+cos(x*12.));
    shift.x += .005*flow*sin(x*27.+uv.y*15.);
    rim += exp(-abs(edge)*81.)*.10;
    [unroll] for (int i=0;i<2;++i) {
        float grid = i==0 ? 9. : 17.;
        float cell = floor(x*grid + i*.27);
        float seed = frac(sin(cell*56.1 + i*11.9 + 1.)*4375.21);
        float fall = -seed*.48 + t*(.63 + 1.94*frac(seed*5.31)) + t*t*.55;
        float q = uv.y - fall;
        float dx = frac(x*grid + i*.27) - .22 - seed*.54 + .045*sin(uv.y*15.+cell);
        float width = .035+.12*seed;
        float tail = smoothstep(-.47,-.025,q);
        float2 p = float2(dx/width, max(q,0.)*grid/width*.68);
        p.x /= .38+.62*tail;
        float cap = saturate(1.-dot(p,p));
        float wet = tail * smoothstep(.16,.42,seed);
        shift += float2(-p.x,p.y)*cap*wet*.040;
        rim += (smoothstep(.0,.32,cap)-smoothstep(.36,.9,cap))*.11*wet;
    }
    shift *= smoothstep(.0,.33,Runoff);
}
float2 bent = saturate(uv + shift);
float3 col = SceneTextureLookup(Parameters,ClampSceneTextureUV(ViewportUVToSceneTextureUV(bent,id),id),id,true).rgb;
col += rim * smoothstep(.0,.3,Runoff) * float3(.77,.85,.66);
float r = length((uv-.5)*float2(1.48,2.1));
float aperture = lerp(1.24,.15,Narrow);
float edgeDark = smoothstep(aperture*.62,aperture+.29,r);
return col*(1.-edgeDark*saturate(Narrow*1.72));
"""

lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary


def build(name):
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

    def custom(code, inputs, prop, kind, y=0):
        pins = []
        for key in inputs:
            pin = u.CustomInput()
            pin.set_editor_property('input_name', key)
            pins.append(pin)
        shader = lib.create_material_expression(material, u.MaterialExpressionCustom, -400, y)
        shader.set_editor_property('inputs', pins)
        shader.set_editor_property('code', code)
        shader.set_editor_property('description', name)
        shader.set_editor_property('output_type', kind)
        for key, expression in inputs.items():
            if not lib.connect_material_expressions(expression, '', shader, key):
                raise RuntimeError(key)
        if not lib.connect_material_property(shader, '', prop):
            raise RuntimeError('Missing output')

    inputs = {}
    if name != 'M_WaterFlecks':
        inputs['Seconds'] = node(u.MaterialExpressionTime, -200)
    if name == 'M_WetVision':
        code = VISION
        material.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
        material.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
        material.set_editor_property('blendable_priority', 5)
        inputs = {'Scene': node(u.MaterialExpressionSceneTexture, 0,
                                scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)}
        for index, key in enumerate(('Runoff', 'Narrow')):
            inputs[key] = node(u.MaterialExpressionScalarParameter, 260+index*180, parameter_name=key, default_value=0.)
    elif name == 'M_Submerged':
        code = DEPTH
        material.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
        material.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
        material.set_editor_property('blendable_priority', 4)
        inputs['Scene'] = node(u.MaterialExpressionSceneTexture, 0,
                               scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
        inputs['DistanceCm'] = node(u.MaterialExpressionSceneTexture, 260,
                                    scene_texture_id=u.SceneTextureId.PPI_SCENE_DEPTH)
        inputs['LampOn'] = node(u.MaterialExpressionScalarParameter, 520, parameter_name='LampOn', default_value=0.)
        inputs['WaterZ'] = node(u.MaterialExpressionScalarParameter, 680, parameter_name='WaterZ', default_value=-50.)
    else:
        material.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
        material.set_editor_property('two_sided', True)
        inputs['Tex'] = node(u.MaterialExpressionTextureCoordinate, 0)
        if name == 'M_WaterFlecks':
            code = FLECKS
            custom(FADE, inputs, u.MaterialProperty.MP_OPACITY, u.CustomMaterialOutputType.CMOT_FLOAT1, 330)
            inputs['Grip'] = node(u.MaterialExpressionVectorParameter, 200, parameter_name='Grip')
            inputs['Beam'] = node(u.MaterialExpressionVectorParameter, 430, parameter_name='Beam')
        else:
            code = FILM
            opacity = node(u.MaterialExpressionConstant, 260, r=.83)
            if not lib.connect_material_property(opacity, '', u.MaterialProperty.MP_OPACITY):
                raise RuntimeError('Missing opacity')

    custom(code, inputs, u.MaterialProperty.MP_EMISSIVE_COLOR, u.CustomMaterialOutputType.CMOT_FLOAT3)
    errors = lib.recompile_material(material)
    if errors or not assets.save_loaded_asset(material, False):
        raise RuntimeError(str(errors))
    u.log('WATER READY ' + path)


if __name__ == '__main__':
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    if project != Path(__file__).resolve().parents[1] / 'ProductionContinues':
        raise RuntimeError('Run within this checkout')
    selection = ('M_PumpWater', 'M_Submerged', 'M_WaterFlecks', 'M_WetVision')
    if '-visiononly' in u.SystemLibrary.get_command_line().lower():
        selection = ('M_WetVision',)
    for asset in selection:
        build(asset)
