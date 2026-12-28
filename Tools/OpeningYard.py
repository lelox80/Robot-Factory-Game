"""Front yard and the disused staff entrance. Paths and lighting in metres."""
zone('01 Yard/Storm')
actor(u.PlayerStart,'First shift',(-23,-2,1.05),4)
stage(0,(-23,-2,0),4)
mesh(works+'Sky',(0,0,0),material='/Game/Kits/Storm/M_StormSky')
fog=actor(u.ExponentialHeightFog,'Water suspended in air',(0,0,2)).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_editor_properties(dict(fog_density=.108,fog_height_falloff=.055,fog_inscattering_luminance=C(.012,.021,.025,1),
    start_distance=0.,enable_volumetric_fog=True,volumetric_fog_distance=5100.,
    volumetric_fog_extinction_scale=1.6,volumetric_fog_scattering_distribution=.18))
sun=actor(u.DirectionalLight,'Cloud cover',(-40,10,40),-34,-54).light_component
sun.set_mobility(u.ComponentMobility.MOVABLE)
sun.set_light_color(C(.39,.58,.72,1))
sun.set_intensity(.255)
sun.set_editor_property('volumetric_scattering_intensity',.65)
for i in range(4):
    mesh(works+'Drops%d'%i,(-16,0,0),scale=(.74,.94,1.7),key='Drops%d'%i)
for i in range(5):mesh(works+'Spatter%d'%i,(-17,0,.01),scale=(.86,.94,1),key='Spatter%d'%i)
zone('01 Yard/Service road')
for x in range(-38,0,4):
    for y in range(-22,24,4):
        mesh(works+'Asphalt',(x,y,0),rng.choice([0,90,180,270]),material='/Game/Kits/Storm/MI_Storm_Paving')
block((-20,0,-.16),(40,48,.32))
mesh(works+'Water',(-19,0,.019),material='/Game/Kits/Storm/MI_Storm_Water')
mesh(works+'Markings',(-20,0,.011))
for y in [-21,21]:
    for x in range(-40,1,3):mesh(works+'Fence',(x,y,0),90)
    block((-20,y,1.5),(40,.3,3))
    for j in range(31):
        f=rng.uniform(.8,1.6)
        mesh(works+'Birch',(rng.uniform(-45,-2),y+rng.uniform(3,14)*(1 if y>0 else -1),-.2),rng.uniform(0,360),(f,)*3)
for y in range(-21,22,3):
    mesh(works+'Fence',(-38,y,0))
    mesh(works+'Birch',(-42-rng.uniform(0,8),y,0),rng.uniform(0,360))
block((-38,0,1.5),(.3,44,3))
for x,y,a in [(-17,-6,9),(-33,12,-10)]:
    mesh(works+'Car',(x,y,0),a)
    block((x,y,.78),(4.5,2.1,1.56),a)
for x,y in [(-30,-18),(-10,18),(-7,-16),(-34,17)]:
    mesh(works+'Birch',(x,y,0),122+x)
    block((x,y,1),(.48,.48,2))
for y in [-11,17]:
    for j in range(4):
        mesh('Cargo',(-6-1.66*j,y,.01),rng.uniform(-5,5),solid=True)
for y in [-33,33]:
    mesh(works+'Tower',(7,y,0))
    mesh(works+'Stack',(16,y+5,0))
    for j in range(3):mesh(works+'Bay',(1,y+10*(j-1),0))
for i in range(2):
    x=-19-i*12
    mesh('Pier600',(x,-12,0))
    block((x,-12,3),(.72,.72,6))
    lamp((x,-11.2,5.93),cold,3.8,14,44,90,-42,True)
point((-18,-3,4),cold,.73,17)
point((-14,-4,2.4),amber,.67,7.3)
zone('01 Yard/Cladding')
split(0,-24,8,28,0,3.2,0,3.1)
split(0,8,24,28,12,3.6,8,3.5)
for y in [-23,-17,-11,-5.7,3.3,8.5,16.9,22.9]:
    for level in range(5):mesh('Pier600',(-.41,y,6*level))
    block((-.4,y,3),(.8,.83,6))
    for z in [6,14,22]:mesh('Extractor',(-.18,y-1.55,z),180)
for y in range(-21,23,6):
    for z in (18,24):mesh('UtilityRun',(-.9,y,z),180)
    for z in (11.8,20.2):
        box((-.18,y,z),(.22,5.68,1.96),iron,False)
        for k in range(8):
            box((-.304,y-2.42+.69*k,z),(.04,.61,1.77),tube if (int(z)+y+k*5)%17==0 else 'M_Steel',False)
for y in (-20,-15,18,21):
    mesh('RibPanel',(-.16,y,0),180)
plaque('Gate',(-1,0,7.65),180,8.6)
box((-1.15,0,3.77),(2.34,6.1,.24))
for y in [-2.7,2.7]:
    box((-1.96,y,1.9),(.14,.14,3.8))
    mesh(works+'Camera',(-1.92,y,3.33),170)
sign('PERSONNEL',(-2.35,0,3.86),180,.32,white)
lamp((-1.41,.03,3.51),amber,4.7,8,52,180,-72,True)
point((-4,0,5),amber,1.35,9)
lamp((-2,0,11.35),cold,2.2,8,62,0,-73)
mesh('Breaker',(-.17,-3.94,.76),180,key='EntrancePower')
point((-1.2,-4.2,2),amber,2.8,3)
for z in [.41,.48]:box((-.2,-2.8,z),(.075,2.8,.048),tube,False)
box((0,0,1.55),(.19,3.15,3.1),'M_Steel',True,key='Personnel')
mark('Outside',(-.58,0,0),180)

zone('02 Personnel/Abandoned shift')
floor(0,12,-8,5,0)
floor(0,12,-8,5,4.4,'M_Steel')
for y in [-8,5]:wall(0,y,12,y,0,4.2)
wall(12,-8,12,5,0,4.2)
for y in [-6,-5.07,-4.14,-3.21]:
    locker(11.25,y,0,180)
for y in [-6.95,-3,3.7]:
    mesh('Trolley',(2.4,y,0),90,solid=True)
mesh('UtilityRun',(6,-7.89,2.7),90)
mesh('Extractor',(11.86,-1.7,2.35),180)
wall(5,-8,5,-3,0,4.2)
box((6.3,2.37,1),(.4,4.2,2))
box((6.3,2.37,2.9),(.4,4.2,.23))
for y in (1,3.7,4.5):box((6.3,y,2.4),(.05,.06,1))
for y in [-6.6,-4.7]:
    mesh('/Game/Kits/Field/ToolCabinet',(7.1,y,0),180,solid=True)
prop('Flask',(7.1,-6.6,.88))
prop('EnamelCup',(7.1,-4.7,.86))
mark('Roster',(7.1,-5.45,1.1))
plaque('Note',(5.18,-5.4,1.58),0,1.15)
mesh('Breaker',(11.87,2.34,.72),180,key='RoofPower')
plaque('Roof',(11.83,2.34,2.86),180,2.43)
sign('ACCESS LOCKED',(11.85,.02,1.74),180,.2,red)
lamp((9.6,2.32,3.87),mint,4.4,6,40,0,-49,True)
hang(6.6,-5.2,3.25,4.2,amber,3.8,radius=6)
point((3,0,2),cold,1.3,7.5)
point((8.7,-.64,2.58),mint,.68,6.7)
point((10.1,-4.58,2.25),amber,.54,4.7)
dust((6,0,2),(11,9,3.6))
stage(1,(4,-1,0),10)

zone('03 Facade/Maintenance ladders')
for p,yaw,low,top,i in [((-3.25,5.4),0,(-4,5.4,0),(-2.33,5.4,4),0),
                        ((-2.45,13.9),90,(-2.45,13.2,4),(-2.45,14.73,8),1)]:
    x,y=p
    mesh(service+'Ladder',(x,y,low[2]),yaw,(1,1.12,1.575))
    mark('Climb%d'%i,low,yaw)
    mark('Top%d'%i,top,yaw)
    for side in (-.57,.57):
        box((x-side*sin(radians(yaw)),y+side*cos(radians(yaw)),low[2]+2.25),(.1,.085,4.5),yaw=yaw)
    point((low[0]-.2,low[1]-.35,low[2]+2.25),amber,1.7,4.6)
mesh(service+'Guard',(-3.42,5.4,1.52),key='Latch')
plaque('Roof',(-.92,5.48,2.16),180,2.54)
for lo,hi in [(4.3,8.5),(9.72,16)]:
    floor(-3.16,-.1,lo,hi,4,'M_Steel')
    rail(-3.12,max(6.42,lo),-3.12,hi,4)
    for y in [lo+.19,hi-.19]:
        box((-1.68,y,3.65),(3,.16,.3))
        box((-1.58,y,2.78),(3.36,.1,.16),pitch=-34)
rail(-3.14,4.34,-.38,4.34,4)
floor(-3.91,-.1,13.99,16.4,8,'M_Steel')
floor(-1.54,-.1,10.38,13.99,8,'M_Steel')
rail(-3.88,14,-3.88,16.4,8)
rail(-3.85,16.35,-.3,16.35,8)
rail(-1.54,10.48,-1.54,13.91,8)
lamp((-3.85,10,11.1),cold,7.7,18,34,-75,-64,True)
point((-1,12,9.75),amber,2.5,6)
box((-.48,12,11.89),(.14,3.8,.66),solid=False)
sign('SERVICE',(-.57,12,11.96),180,.46,cold)
stage(2,(1,12,8),0)
zone('03 Facade/Enclosed bridge')
for y in [9.6,14.4]:wall(0,y,26,y,5,9)
floor(0,26,9.6,14.4,14,'M_Steel')
floor(0,26,9.6,14.4,5.3,'M_Steel')
for x in range(1,34,2):
    mesh(service+'Deck200',(x,12,8))
    for y in [10.96,13.04]:mesh(service+'Rail200',(x,y,8))
block((17,12,7.88),(34,2,.24))
for y in [10.96,13.04]:
    block((17,y,8.65),(34,.1,1.3))
    for x in range(3,34,5):box((x,y,10.9),(.075,.075,6.2),iron,False)
for x in [3,9,15,21]:
    mesh('UtilityRun',(x,9.72,9.6),90)
    mesh('Extractor',(x,14.25,8.8),-90)
    dust((x,12,9.7),(6,4,3.5))
for x in [5,17,28]:hang(x,12,11.45,13.77,amber if x==17 else cold,3.35,radius=8)
mesh(press+'WalkPanel',(34,12,8),scale=(2,1,1),key='Leaf')
a=box((36,12,7.87),(4,2,.26),key='Brittle')
a.static_mesh_component.set_visibility(False)
mark('Snap',(35.85,12,8))
mark('DropZone',(36,12,1.36))
for y in [10.96,13.04]:rail(34,y,38,y,8)
for y in [10.45,13.55]:
    box((36,y,7.61),(4.4,.15,.25))
