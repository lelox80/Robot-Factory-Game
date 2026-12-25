"""Reapply the Gate 03 lighting study to the isolated THALOS world."""
from pathlib import Path
import sys
import unreal as u

root = Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == root
sys.path.insert(0, str(root / 'Tools'))
import DustKit

levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/THALOS')
wp = u.WorldPartitionBlueprintLibrary
wp.load_actors([d.guid for d in wp.get_actor_descs()])
all_actors = actors.get_all_level_actors()
assert len(all_actors) > 1100
V, R, C = u.Vector, u.Rotator, u.LinearColor
asset = u.EditorAssetLibrary.load_asset
cube = asset('/Engine/BasicShapes/Cube')
housing = asset('/Game/Kits/ServiceAccess/CageLamp')
metal = asset('/Game/Kits/ServiceAccess/M_Night')
bulb = asset('/Game/Arrival/Works/M_Window')
assert cube and housing and metal and bulb

def props(ob, **attrs):
    for k,v in attrs.items():
        ob.set_editor_property(k,v)

def edit(a):
    a.modify()
    c = a.light_component
    c.modify()
    return c

def place(cls, label, position, rot=None):
    name = 'Study_' + label
    a = next((ob for ob in all_actors if ob.get_actor_label()==name),None)
    if not a:
        a = actors.spawn_actor_from_class(cls, V(*position))
    assert isinstance(a, cls)
    a.modify()
    a.set_actor_label(name)
    a.set_folder_path('Entrance/Atmosphere/Night')
    a.set_actor_location_and_rotation(V(*position),rot or R(),False,True)
    return a

def mesh(label, pos, model, mat, scale=(1,1,1), rot=None):
    a = place(u.StaticMeshActor, label, pos, rot)
    c = a.static_mesh_component
    c.modify()
    c.set_static_mesh(model)
    c.set_material(0,mat)
    c.set_collision_profile_name('NoCollision')
    c.set_cast_shadow(False)
    a.set_actor_scale3d(V(*scale))
    return a

def marker(label,pos,pitch,yaw):
    a = mesh(label,pos,cube,metal,(.1,.1,.1),R(pitch=pitch,yaw=yaw))
    props(a,tags=[u.Name('Arrival_'+label)],is_spatially_loaded=False)
    a.static_mesh_component.set_visibility(False)
    a.set_actor_hidden_in_game(True)

marker('ViewStaff',(2740,-90,100),0,17)
marker('ViewPress',(3560,-2180,-482),7,8)
marker('ViewAisle',(4830,-2430,-482),3,-158)

cold=(.49,.78,.85)
mist=(.55,.79,.69)
amber=(1.,.51,.19)

def beam(label, pos, pitch, yaw, radius, angle, power, fog, color, shadow=False):
    a=place(u.SpotLight,label,pos,R(pitch=pitch,yaw=yaw))
    props(a,tags=[u.Name('WorkshopAccent')])
    c=edit(a)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    props(c,use_inverse_squared_falloff=False,attenuation_radius=float(radius),
          inner_cone_angle=angle*.38,outer_cone_angle=float(angle),source_radius=6.,
          light_falloff_exponent=2.3,volumetric_scattering_intensity=float(fog))
    c.set_cast_shadows(shadow)
    c.set_light_color(C(*color,1))
    c.set_intensity(float(power))

# The same light kit is bolted under the exterior landing and above the press line.
def cage(name, x, y, z, scale):
    mesh(name+'Frame',(x,y,z),housing,metal,(scale,)*3)
    mesh(name+'Tube',(x,y,z-19*scale),cube,bulb,(.22*scale,1.52*scale,.05*scale))
    if name != 'Landing':
        # A pair of hangers terminates in the roof slab above the lower factory.
        for side in (-1,1):
            mesh(name+'Rod'+str(side+1),(x,y+side*61,(z+1244)*.5),cube,metal,
                 (.045,.045,(1244-z)/100))

cage('Landing',1935,-1760,2254,1.12)
beam('Switchback',(1920,-1760,2224),-66,122,2300,34,8.3,4.35,cold)
beam('GatePool',(-56,205,329),-64,163,670,42,2.2,1.3,amber)
beam('StaffEntry',(2290,0,305),-71,10,520,36,3.8,4.2,mist,True)
beam('BreakRoom',(2500,-610,305),-69,50,495,33,3.6,4.7,cold)
beam('Gantry',(2850,-1940,1009),-62,0,435,31,4.3,12.,cold)
cage('Press',4230,-2120,112,1.)
beam('Stamp',(4230,-2120,86),-67,53,890,30,6.4,4.5,mist,True)
cage('Aisle',3890,-2600,97,1.)
beam('Rollers',(3890,-2600,70),-72,-42,870,34,6.5,5.7,cold)

# Absolute values keep repeat runs deterministic. Keep the route readable without
# illuminating every metre of floor, especially in the break room and QC passage.
points={
    (-81,205):2.1,(-81,-205):2.3,(-146,-567):1.1,(-910,-492):.83,
    (1825,0):1.32,(2250,0):.45,(3030,40):0,(3230,0):.47,
    (2510,-600):.32,(2840,618):0,(2280,562):.31,(2230,-834):.62,
    (1130,-983):.53,(1402,-1048):1.06,(1635,-1190):1.3,
    (2034,-1720):.57,(2364,-1940):.62,(2850,-1940):.18,(3800,-1940):.51,
    (2900,-2110):.38,(3950,-1940):.41,
    (3410,-2060):.85,(3640,-2060):.89,(4270,-2175):.65,
    (4350,-1915):1.39,(4590,-1860):1.45,(3970,-2050):1.2,(4870,-2160):1.3,
    (4180,-2700):.58,(3650,-2640):.52,(3060,-2010):.46,(4710,-3190):.48,
}
seen=set()
for a in all_actors:
    label=a.get_actor_label()
    if label.startswith('Study_'): continue
    p=a.get_actor_location()
    x,y,z=round(p.x),round(p.y),round(p.z)
    if isinstance(a,u.ExponentialHeightFog):
        a.modify()
        f=a.get_component_by_class(u.ExponentialHeightFogComponent)
        f.modify()
        props(f,fog_density=.132,fog_height_falloff=.055,
              fog_inscattering_luminance=C(.012,.021,.025,1),
              start_distance=170.,enable_volumetric_fog=True,volumetric_fog_distance=5100.,
              volumetric_fog_extinction_scale=1.6,volumetric_fog_scattering_distribution=.18)
        seen.add('haze')
    elif isinstance(a,u.DirectionalLight):
        c=edit(a)
        c.set_light_color(C(.39,.58,.72,1))
        c.set_intensity(.235)
        props(c,volumetric_scattering_intensity=.65)
        seen.add('sun')
    elif isinstance(a,u.SpotLight):
        c=edit(a)
        value={-2820:1.75,2140:.54,1980:1.7,-80:1.22}.get(x)
        if value is not None:
            c.set_intensity(value)
            c.set_cast_shadows(x in (1980,-80))
            props(c,volumetric_scattering_intensity=.72)
    elif isinstance(a,u.PointLight):
        if (x,y)==(4090,-2450): continue  # Keep the first-aid marker's illumination.
        c=edit(a)
        value=points.get((x,y))
        if value is None:
            value={1830:.85,1570:1.1 if y < 0 else .49,-2330:.73,-5320:1.3,-7820:1.3}.get(x)
        if value is None:
            u.log('NIGHT unchecked point '+str((x,y,z)))
            continue
        c.set_intensity(float(value))
        props(c,volumetric_scattering_intensity=.37)
        c.set_cast_shadows(x in (-81,1825))
        seen.add((x,y))
    elif label.startswith('T03_Window') and (z==317 and (x>2900 or x==2302) or z==2490):
        a.modify()
        a.static_mesh_component.modify()
        a.static_mesh_component.set_material(0,metal)
assert 'sun' in seen and 'haze' in seen and len(seen)>27
DustKit.place_zones()
assert levels.save_current_level()
u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
u.log('NIGHT MAP READY '+str(len(seen)))
