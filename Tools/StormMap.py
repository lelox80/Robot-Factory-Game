"""Install the storm skybox and selective exterior fill, in the second study only."""
from pathlib import Path
import unreal as u

root=Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent==root
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
kit='/Game/Kits/Storm'
works='/Game/Arrival/Works/'
fill=1.20

def props(o,**kw):
    for k,v in kw.items():
        o.set_editor_property(k,v)
    return o

def load_or_make(name,cls,factory):
    p=kit+'/'+name
    ob=assets.load_asset(p) if assets.does_asset_exist(p) else tools.create_asset(name,kit,cls,factory())
    assert isinstance(ob,cls),name
    ob.modify()
    return ob

src=root/'AssetKits'/'Storm'/'T_StormClouds.hdr'
assert src.exists()
if not assets.does_asset_exist(kit+'/T_StormClouds') or '-rebakestorm' in u.SystemLibrary.get_command_line().lower():
    task=props(u.AssetImportTask(),filename=str(src),destination_path=kit,
               automated=True,save=False,replace_existing=True,replace_existing_settings=True)
    tools.import_asset_tasks([task])
tex=assets.load_asset(kit+'/T_StormClouds')
assert isinstance(tex,u.TextureCube),str(tex)
props(tex,filter=u.TextureFilter.TF_TRILINEAR,srgb=False,max_texture_size=1024,
      compression_settings=u.TextureCompressionSettings.TC_HDR_COMPRESSED)
assert assets.save_loaded_asset(tex,False)
sky=load_or_make('M_StormSky',u.Material,u.MaterialFactoryNew)
lib.delete_all_material_expressions(sky)
props(sky,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True,is_sky=True)
def node(kind,x,y,**kwargs):
    return props(lib.create_material_expression(sky,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
def wire(src,dst,pin,channel=''):
    assert lib.connect_material_expressions(src,channel,dst,pin),pin

camera=node('CameraVectorWS',-995,0)
direction=node('Multiply',-755,0,const_b=-1.)
sample=node('TextureSample',-505,0,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
gain=node('ScalarParameter',-510,315,parameter_name='Sky radiance',default_value=6.0)
radiance=node('Multiply',-240,0)
wire(camera,direction,'A')
wire(direction,sample,'UVs')
wire(sample,radiance,'A','RGB')
wire(gain,radiance,'B')
assert lib.connect_material_property(radiance,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert assets.save_loaded_asset(sky,False)

# Reuse the level's ambient term. Brightening a global skylight would also lift
# the unlit rooms. Only outdoor surfaces receive the extra diffuse sky fill.
ambient={'M_Yard':.032,'M_Paint':.041,'M_Water':.021,'M_Paving':.026}
overrides={}
for name,value in ambient.items():
    base=assets.load_asset(works+name)
    assert base
    mi=load_or_make('MI_Storm_'+name[2:],u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew)
    lib.set_material_instance_parent(mi,base)
    assert lib.set_material_instance_scalar_parameter_value(mi,'Ambient tint',value*fill)
    lib.update_material_instance(mi)
    assert abs(lib.get_material_instance_scalar_parameter_value(mi,'Ambient tint')-value*fill)<.00001
    assert assets.save_loaded_asset(mi,False)
    overrides[base.get_path_name()]=mi
    overrides[mi.get_path_name()]=mi

levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/THALOS')
wp=u.WorldPartitionBlueprintLibrary
wp.load_actors([d.guid for d in wp.get_actor_descs()])
pool=actors.get_all_level_actors()
assert len(pool)>1100
cube=assets.load_asset('/Engine/BasicShapes/Cube')
exterior=set('Bay Shell Galleries Stack Tower Cyclones Crown Bridge Portal Gate Cover Camera Fence Birch Approach Asphalt Markings Water Car Planters Linen Crates'.split())
changed={}
dedicated={'Car':'/Game/Kits/Estate/M_Estate', 'Birch':'/Game/Kits/Birch/M_Birch'}
retained=set()
skies=0
for a in pool:
    if not isinstance(a,u.StaticMeshActor): continue
    c=a.static_mesh_component
    model=c.get_editor_property('static_mesh')
    if not model: continue
    name=model.get_name()
    if a.get_actor_label().startswith('T03_Sky'):
        a.modify()
        c.modify()
        c.set_static_mesh(cube)
        c.set_material(0,sky)
        c.set_collision_profile_name('NoCollision')
        c.set_cast_shadow(False)
        props(c,affect_distance_field_lighting=False,visible_in_ray_tracing=False)
        a.set_actor_scale3d(u.Vector(490,490,490))
        a.set_actor_location(u.Vector(0,0,0),False,True)
        props(a,is_spatially_loaded=False)
        skies+=1
        continue
    if name not in exterior or not model.get_path_name().startswith(works): continue
    mat=c.get_material(0)
    if name in dedicated and mat and mat.get_path_name().split('.')[0]==dedicated[name]:
        retained.add(name)
        continue
    if not mat or mat.get_path_name() not in overrides: continue
    a.modify()
    c.modify()
    c.set_material(0,overrides[mat.get_path_name()])
    changed[name]=changed.get(name,0)+1
assert skies==1 and {'Gate','Portal','Car','Crown','Asphalt','Tower','Water'} <= (changed.keys()|retained),(skies,changed)
assert levels.save_current_level()
u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
u.log('STORM MAP READY '+str((skies,sum(changed.values()),changed)))
