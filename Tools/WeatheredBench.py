"""A disposable isolated level for testing kit placement without the production map.
Run the Python commandlet from the trial only. The map is outside the cooked paths.
"""
from pathlib import Path
import sys
import unreal as u
root=Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file() and Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent==root
sys.path.insert(0,str(root/'AssetKits'/'Weathered'))
import kit_material as kit

V=u.Vector
R=lambda yaw=0,pitch=0:u.Rotator(yaw=yaw,pitch=pitch,roll=0)
a=u.get_editor_subsystem(u.EditorActorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
folder='/Game/Kits/Weathered/'
series='-testseries' in u.SystemLibrary.get_command_line().lower()
sample='/Game/PrivateTests/'+('WeatheredSeries' if series else 'WeatheredBench')
w=u.EditorLoadingAndSavingUtils.new_blank_map(False)
assert w
mat=u.EditorAssetLibrary.load_asset(folder+'MI_Weathered_Outside')
assert mat
def component(name,yaw=0):
    mesh=u.EditorAssetLibrary.load_asset('/Game/Kits/ServiceAccess/'+name)
    assert mesh
    actor=a.spawn_actor_from_class(u.StaticMeshActor,V(0,0,0),R(yaw))
    c=actor.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_material(0,mat)
    c.set_collision_profile_name('NoCollision')
    return actor
def move(obj,x,y,z,yaw=0):
    dest=V(x,y,z)
    obj.set_actor_location_and_rotation(dest,R(yaw),False,True)
    assert (obj.get_actor_location()-dest).length()<.1
    assert abs((obj.get_actor_rotation().yaw-yaw+180)%360-180)<.1
def copy(obj,x,y,z,yaw):
    # A second placement shares the mesh and material, with a new transform.
    source=obj.static_mesh_component.get_editor_property('static_mesh')
    other=component(source.get_name())
    assert other.static_mesh_component.get_editor_property('static_mesh')==source
    assert other and other!=obj
    move(other,x,y,z,yaw)
    assert other.static_mesh_component.get_material(0)==mat
    return other

screen=component('Wall600')
move(screen,185,-600,0,180)
walls=[screen,copy(screen,185,0,0,180),copy(screen,185,600,0,180)]
column=component('Column600')
move(column,54,-300,0,0)
posts=[column,copy(column,54,300,0,180)]
manifold=component('Manifold600')
move(manifold,-80,0,310,90)
pipes=[manifold,copy(manifold,-80,-600,310,90),copy(manifold,-80,600,310,90)]
# Rebuild a round corner and return to the straight arrangement.
move(walls[2],-120,300,0,90)
move(walls[2],185,600,0,180)
# Simulate a moving component, pin once, then move again before saving.
travel=copy(column,0,925,0,90)
travel.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
parts=walls+posts+pipes+[travel]
if series:
    # Nine identical six metre assemblies. Use a straight view so copies
    # are easy to compare with no change in projected size or illumination.
    for i in (-4,-3,-2,2,3,4):
        parts.append(copy(manifold,-80,600*i,310,90))
        parts.append(copy(screen,185,600*i,0,180))
    for i in (-4,-3,-2,1,2,3):
        parts.append(copy(column,54,300+600*i,0,0))
    move(travel,27,3850,0,270)
counts=kit.prepare_mobility(parts,[folder+'M_Weathered'])
assert counts=={'auto':len(parts)-1,'pinned':1},counts
if not series: move(travel,27,989,0,270)
for index,actor in enumerate(parts):
    actor.set_actor_label('BenchModule_%02d'%index)
    assert actor.static_mesh_component.get_material(0)==mat
sun=a.spawn_actor_from_class(u.DirectionalLight,V(-609,-405,926),R(24,-20))
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_intensity(1.05)
fill=a.spawn_actor_from_class(u.PointLight,V(-424,385,344),R())
fill.light_component.set_mobility(u.ComponentMobility.MOVABLE)
fill.light_component.set_intensity(34.)
fill.light_component.set_editor_property('attenuation_radius',1440.)
cam=a.spawn_actor_from_class(u.CameraActor,V(-747,-81,211),R(6,7))
cam.set_editor_property('auto_activate_for_player',next(getattr(u.AutoReceiveInput,k) for k in dir(u.AutoReceiveInput) if k.startswith('PLAYER') and k.endswith('0')))
cam.camera_component.set_field_of_view(77)
if series:
    move(cam,-2830,0,299,0)
    cam.camera_component.set_field_of_view(91)
    cam.camera_component.set_editor_property('aspect_ratio',5.0)
    fill.light_component.set_intensity(0.)
a.spawn_actor_from_class(u.PlayerStart,V(-3460,0,290) if series else V(-747,-81,211),R(6,7))
assert u.EditorLoadingAndSavingUtils.save_map(w,sample)
assert levels.load_level(sample)
saved=[obj for obj in a.get_all_level_actors() if obj.get_actor_label().startswith('BenchModule_')]
assert len(saved)==len(parts)
assert all(obj.static_mesh_component.get_material(0)==mat for obj in saved)
u.log('BENCH READY '+str((len(saved),counts,sample)))
