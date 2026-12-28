"""Author FactoryOpening in Unreal. Run the two kit imports first.
Existing levels are protected. -ReauthorOpening replaces only this generated map.
All dimensions are metres, the reference plane of a floor or landmark is its top.
"""
from pathlib import Path
from math import atan2, cos, sin, degrees, radians, hypot, ceil
from collections import defaultdict
from functools import lru_cache
import random
import json
import unreal as u

levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.EditorActorSubsystem)
root=Path(__file__).resolve().parents[1]
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent==root
target='/Game/FactoryOpening'
exists=u.EditorAssetLibrary.does_asset_exist(target)
if exists and '-reauthoropening' not in u.SystemLibrary.get_command_line().lower():
    raise RuntimeError('FactoryOpening exists. Save authored changes before explicit regeneration.')
assert levels.load_level('/Game/Workshop')
display={}
for a in editor.get_all_level_actors():
    for t in a.tags:
        if str(t) in ('QC_Aim','QC_Hint','QC_Menu'):
            c=a.static_mesh_component
            display[str(t)[3:]]=(c.static_mesh.get_path_name(),c.get_material(0).get_path_name())
assert len(display)==3
if exists:
    assert levels.load_level(target)
    owned=[a for a in editor.get_all_level_actors() if a.actor_has_tag('OpeningAuthor')]
    assert len(owned)>0 or '-repairblankopening' in u.SystemLibrary.get_command_line().lower()
    if owned: assert editor.destroy_actors(owned)
else:
    assert levels.new_level(target,False)

V,R,C=u.Vector,u.Rotator,u.LinearColor
cold=(.45,.72,.92)
amber=(1.,.51,.19)
red=(1.,.08,.025)
mint=(.43,.93,.74)
iron='/Game/Kits/ServiceAccess/M_Night'
tube='/Game/Arrival/Works/M_Window'
works='/Game/Arrival/Works/'
kit='/Game/Kits/Dispatch/'
service='/Game/Kits/ServiceAccess/'
press='/Game/Kits/Stamping/'
cube='/Engine/BasicShapes/Cube'
white=(.94,.88,.70)
rng=random.Random(3104)
parts=defaultdict(list)
marks={}
folder='00 System'
def zone(name):
    global folder
    folder=name
def vec(p):return V(*(100.*k for k in p))
@lru_cache(None)
def asset(name):
    a=u.load_asset(name if name.startswith('/') else kit+name)
    assert a,name
    return a
def supply_bus(p):
    # The roof bridge has its own motion relays. Workshop and high bay keep their circuits.
    if folder=='03 Facade/Enclosed bridge':
        return 'Bridge%d'%min(2,int(p[0]//11))
    if folder.startswith(('01 Yard/','02 Personnel/','03 Facade/')) and folder not in (
            '01 Yard/Tree line','01 Yard/Spur road','01 Yard/Outer perimeter','01 Yard/Storm'):
        return 'YardCircuit'
    return ''

def actor(cls,label,p,yaw=0,pitch=0,tags=()):
    a=editor.spawn_actor_from_class(cls,vec(p),R(yaw=yaw,pitch=pitch))
    assert a,label
    a.set_actor_label(label)
    a.set_folder_path(folder)
    if cls in (u.PointLight,u.SpotLight) and supply_bus(p):tags=[*tags,supply_bus(p)]
    a.set_editor_property('tags',['OpeningAuthor',*tags])
    return a
def setmesh(c,name,mat,solid):
    c.set_static_mesh(asset(name))
    if mat:c.set_material(0,asset(mat))
    c.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
    if mat==tube or name==works+'Sky' or name.startswith('/Game/Kits/Horizon/Far'):c.set_cast_shadow(False)
def mesh(name,p,yaw=0,scale=(1,1,1),solid=False,key=None,material=None,pitch=0):
    if not key:
        parts[folder,name,material,solid].append((p,yaw,pitch,scale))
        return
    assert key not in marks,key
    a=actor(u.StaticMeshActor,key,p,yaw,pitch,['Kit_'+key,'NoTraversal'])
    c=a.static_mesh_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    setmesh(c,name,material,solid)
    a.set_actor_scale3d(V(*scale))
    marks[key]=a
    return a
def box(p,d,mat='M_Steel',solid=True,yaw=0,key=None,pitch=0):
    return mesh(cube,p,yaw,d,solid,key,mat,pitch)
def block(p,d,yaw=0):
    parts[folder,cube,'invisible',True].append((p,yaw,0,d))
def mark(name,p,yaw=0):
    a=box(p,(.02,)*3,iron,False,yaw,name)
    a.static_mesh_component.set_visibility(False)
    a.static_mesh_component.set_cast_shadow(False)
    return a
def path(index,points):
    x,y,z=points[0]
    px,py,_=points[1]
    mark('Guard%d'%index,(x,y,z),degrees(atan2(py-y,px-x)))
    for i,p in enumerate(points):mark('Route%d_%d'%(index,i),p)
def dust(p,d):
    a=actor(u.StaticMeshActor,'Airborne dust',p,tags=['NightDust'])
    c=a.static_mesh_component
    setmesh(c,cube,'/Game/Kits/NightFX/Dust_Lit',False)
    c.set_visibility(False)
    c.set_cast_shadow(False)
    a.set_actor_scale3d(V(*d))
def finish():
    for (group,name,mat,solid),items in parts.items():
        zone(group)
        # Older kits have no instancing permutation. Keep their authored materials
        # and emit those as ordinary actors without modifying any reference kit.
        if ((name=='StripLight' and supply_bus(items[0][0])) or name in (works+'Sky',works+'Birch',works+'Car') or name.startswith('/Game/Kits/ShiftDesk/') or
                (not mat and any(slot.material_interface and slot.material_interface.get_name()=='M_Foundry'
                                 for slot in asset(name).get_editor_property('static_materials'))) or
                name.startswith('/Game/Kits/Field/') or name.startswith('/Game/Factory/') or
                mat==tube or (mat and mat.startswith('/Game/Factory/'))):
            for p,yaw,pitch,scale in items:
                bus=supply_bus(p) if name=='StripLight' or mat==tube else ''
                a=actor(u.StaticMeshActor,name.split('/')[-1],p,yaw,pitch,[bus] if bus else [])
                setmesh(a.static_mesh_component,name,mat,solid)
                a.set_actor_scale3d(V(*scale))
            continue
        origin=items[0][0]
        a=actor(u.OpeningBatch,name.split('/')[-1]+' '+str(mat or '').split('/')[-1],origin)
        if group=='08 High bay/Grid' and name=='StripLight':
            a.set_editor_property('tags',['OpeningAuthor','GridTube'])
        c=a.get_editor_property('pieces')
        setmesh(c,name,mat if mat!='invisible' else None,solid)
        if mat=='invisible':
            c.set_visibility(False)
            c.set_cast_shadow(False)
            a.set_actor_hidden_in_game(True)
        transforms=[u.Transform(location=vec(p),rotation=R(yaw=yaw,pitch=pitch),scale=V(*scale)) for p,yaw,pitch,scale in items]
        c.add_instances(transforms,False,True,False)
        assert c.get_instance_count()==len(items)
        c.modify()
    assert all('Start%d'%i in marks for i in range(9))
    editor.set_selected_level_actors([])
    assert levels.save_current_level()
    u.log('OPENING PASSED  %s assemblies, %s modules, %s bindings'%(len(parts),sum(map(len,parts.values())),len(marks)))
def span(a,b,step):
    count=max(1,ceil(abs(b-a)/step-.000001))
    for k in range(count):
        yield a+(k+.5)*(b-a)/count,abs(b-a)/count
def floor(x1,x2,y1,y2,z,mat='M_Floor'):
    for x,w in span(x1,x2,4):
        for y,d in span(y1,y2,4):
            box((x,y,z-.1),(w,d,.2),mat)
def wall(x1,y1,x2,y2,z,h):
    if h<=0:return
    vertical=x1==x2
    assert vertical or y1==y2
    for t,w in span(y1 if vertical else x1,y2 if vertical else x2,4):
        for top,d in span(z,z+h,4):
            mesh('Wall400',(x1 if vertical else t,t if vertical else y1,top-d/2),0 if vertical else 90,(1,w/4,d/4),True)
def split(x,y1,y2,h,mid,width=3,bottom=0,height=3.6):
    for lo,hi in [(y1,mid-width/2),(mid+width/2,y2)]:
        if hi>lo:wall(x,lo,x,hi,0,h)
    if bottom:wall(x,mid-width/2,x,mid+width/2,0,bottom)
    wall(x,mid-width/2,x,mid+width/2,bottom+height,h-bottom-height)
    for y in [mid-width/2,mid+width/2]:
        box((x,y,bottom+height/2),(.46,.22,height))
    box((x,mid,bottom+height+.13),(.44,width+.4,.26))
def rail(x1,y1,x2,y2,z):
    angle=degrees(atan2(y2-y1,x2-x1))
    length=hypot(y2-y1,x2-x1)
    for t,w in span(0,length,2):
        mesh(service+'Rail200',(x1+(x2-x1)*t/length,y1+(y2-y1)*t/length,z),angle,(w/2,1,1))
    block(((x1+x2)/2,(y1+y2)/2,z+.54),(length,.095,1.08),angle)
def stairs(x1,x2,y,width,z1,z2):
    run=abs(x2-x1)
    rise=z2-z1
    n=ceil(abs(rise)/.16)
    for i in range(n):
        top=z1+rise*(i+(rise>0))/n
        x=x1+(i+.5)*(x2-x1)/n
        # A small overlap prevents precision gaps in downward traces at tread seams.
        box((x,y,top-.109),(run/n+.008,width,.218))
        box((x,y,top+.002),(.034,width,.007),iron,False)
    for side in (-1,1):
        for i in range(0,n+1,4):
            box((x1+(x2-x1)*i/n,y+side*width/2,z1+rise*i/n+.48),(.055,.055,1.16))
        for dz in (-.22,.55,1.02):
            box(((x1+x2)/2,y+side*width/2,(z1+z2)/2+dz),(hypot(run,rise),.095,.12),yaw=0 if x2>x1 else 180,pitch=degrees(atan2(rise,run)))
def point(p,color=cold,power=1,radius=6,tag=''):
    c=actor(u.PointLight,tag or 'Bounce',p,tags=([tag] if tag else [])).light_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_properties(dict(use_inverse_squared_falloff=False,attenuation_radius=radius*100.,light_falloff_exponent=2.2,volumetric_scattering_intensity=.32))
    c.set_cast_shadows(False)
    c.set_light_color(C(*color,1))
    c.set_intensity(power)
def lamp(p,color=cold,power=5,radius=14,angle=46,yaw=0,pitch=-90,shadow=False,tag=''):
    x,y,z=p
    mesh('StripLight',p,yaw)
    c=actor(u.SpotLight,tag or 'Pool',(x,y,z-.11),yaw,pitch,[tag] if tag else ['WorkshopAccent']).light_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_properties(dict(use_inverse_squared_falloff=False,attenuation_radius=radius*100.,source_radius=6.,light_falloff_exponent=2.2,inner_cone_angle=.42*angle,outer_cone_angle=float(angle),volumetric_scattering_intensity=2.4))
    c.set_cast_shadows(shadow)
    c.set_light_color(C(*color,1))
    c.set_intensity(power)
def sign(text,p,yaw=180,size=.45,color=amber):
    a=actor(u.TextRenderActor,text,p,yaw)
    c=a.get_component_by_class(u.TextRenderComponent)
    c.set_text(text)
    c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    c.set_vertical_alignment(u.VerticalTextAligment.EVRTA_TEXT_CENTER)
    c.set_world_size(size*100.)
    c.set_text_render_color(u.Color(*[int(v*255) for v in color],255))
    c.set_cast_shadow(False)
def plaque(name,p,yaw,width):
    x,y,z=p
    box(p,(.06,width+.12,width*.5+.12),'M_Steel',False,yaw)
    # Plane local X spans the width. Rotate its normal into the hall.
    a=actor(u.StaticMeshActor,name+' enamel',(x+.04*cos(radians(yaw)),y+.04*sin(radians(yaw)),z),yaw+90)
    a.set_actor_rotation(R(yaw=yaw-90,roll=90),False)
    a.set_actor_scale3d(V(width,width*.5,1))
    setmesh(a.static_mesh_component,'/Engine/BasicShapes/Plane','/Game/Kits/Wayfinding/M_'+name,False)
def prop(name,p,yaw=0):
    mesh('/Game/Kits/Field/'+name,p,yaw,key='Field%d'%len(marks))
def locker(x,y,z,yaw):
    def at(a,b,c):
        f=radians(yaw)
        return x+a*cos(f)-b*sin(f),y+a*sin(f)+b*cos(f),z+c
    for s in (-.4,.4):box(at(0,s,1.12),(.85,.05,2.24),yaw=yaw)
    box(at(-.41,0,1.12),(.05,.81,2.24),yaw=yaw)
    box(at(0,0,2.22),(.85,.81,.05),yaw=yaw)
    block(at(0,0,1.06),(.76,.8,2.12),yaw)
    mesh('/Game/Hall/SM_LockerDoor',at(.39,.38,0),yaw,key='Door%d'%len(marks))
def stage(i,p,yaw=0):
    mark('Start%d'%i,p,yaw)
def hang(x,y,z,roof,color=cold,power=5,**kwargs):
    for dx in [-.58,.58]:box((x+dx,y,(z+roof)/2),(.025,.025,roof-z),iron,False)
    lamp((x,y,z),color,power,**kwargs)
def supply(x,y,z=0):
    mesh('/Game/Kits/Field/ToolCabinet',(x,y,z),180,solid=True)
    prop('FirstAid',(x,y,z+.95),180)
    point((x-.3,y,z+1.35),mint,.9,2.3)
def sub(name):
    path=root/'Tools'/('Opening'+name+'.py')
    exec(compile(path.read_text(encoding='utf-8-sig'),str(path),'exec'),globals().copy())
for key,(model,mat) in display.items():
    mesh(model,(0,0,-10),key=key,material=mat)
sub('Yard')
sub('Dispatch')
sub('Access')
sub('Bay')
sub('Crane')
finish()
