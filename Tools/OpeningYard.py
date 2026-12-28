"""Front yard and the disused staff entrance. Paths and lighting in metres."""
zone('01 Yard/Storm')
actor(u.PlayerStart,'First shift',(-23,-2,1.05),4)
stage(0,(-23,-2,0),4)
mesh(works+'Sky',(0,0,0),scale=(3,3,3),material='/Game/Kits/Storm/M_StormSky')
fog=actor(u.ExponentialHeightFog,'Water suspended in air',(0,0,2)).get_component_by_class(u.ExponentialHeightFogComponent)
fog.set_editor_properties(dict(fog_density=.154,fog_height_falloff=.16,fog_inscattering_luminance=C(.023,.037,.053,1),
    start_distance=0.,enable_volumetric_fog=True,volumetric_fog_distance=5200.,
    volumetric_fog_extinction_scale=2.65,volumetric_fog_scattering_distribution=.31))
sun=actor(u.DirectionalLight,'Cloud cover',(-40,10,40),-34,-54).light_component
sun.set_mobility(u.ComponentMobility.MOVABLE)
sun.set_light_color(C(.39,.58,.72,1))
sun.set_intensity(.255)
sun.set_editor_property('volumetric_scattering_intensity',1.18)
for i in range(4):
    drops=mesh(works+'Drops%d'%i,(-17.4,0,0),scale=(.68,.94,1.7),key='Drops%d'%i,
               material='/Game/Kits/Entry/M_Rain')
    drops.static_mesh_component.set_cast_shadow(False)
for i in range(5):mesh(works+'Spatter%d'%i,(-18.03,0,.021),scale=(.8,.94,1),key='Spatter%d'%i)
zone('01 Yard/Service road')
for x in range(-38,0,4):
    for y in range(-22,24,4):
        mesh(works+'Asphalt',(x,y,0),rng.choice([0,90,180,270]),material='/Game/Kits/Storm/MI_Storm_Paving')
block((-20,0,-.16),(40,48,.32))
mesh(works+'Water',(-19,0,.019),material='/Game/Kits/Storm/MI_Storm_Water')
mesh(works+'Markings',(-20,0,.011))
sub('Horizon')
zone('01 Yard/Service road')
for x,y,a in [(-17,-6,9),(-33,12,-10)]:
    mesh(works+'Car',(x,y,0),a)
    block((x,y,.78),(4.5,2.1,1.56),a)
for x,y in [(-30,-18),(-10,18),(-22,-16),(-34,17)]:
    mesh(works+'Birch',(x,y,0),122+x)
    block((x,y,1),(.48,.48,2))
for y in [-10.05,17]:
    for j in range(2):
        mesh('Cargo',(-13.7-1.66*j,y,.01),rng.uniform(-5,5),solid=True)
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
# A cold sky wash gives the unpowered buildings a readable silhouette.
zone('01 Yard/Storm')
point((-12,1,7),(.32,.44,.60),.70,24)
# Cloud light through the switch-room grille. No electric fittings on this circuit.
point((-7.1,-11.08,3.8),(.38,.57,.74),.60,9.3)
point((-4.03,-16.53,3.2),(.33,.51,.64),.33,7.8)
point((-5.1,-.38,4.14),(.36,.48,.60),.28,7.8)
sub('Front')
zone('03 Facade/Enclosed bridge')
for y in [9.6,14.4]:wall(0,y,26,y,5,9)
floor(0,26,9.6,14.4,14,'M_Steel')
floor(0,26,9.6,14.4,5.3,'M_Steel')
for x in range(1,34,2):
    mesh(service+'Deck200',(x,12,8))
    for y in [10.96,13.04]:
        if x>1 or y>12:mesh(service+'Rail200',(x,y,8))
block((17,12,7.88),(34,2,.24))
for y in [10.96,13.04]:
    start=2 if y<12 else 0  # bent first section belongs to the breach
    block(((34+start)/2,y,8.65),(34-start,.1,1.3))
    for x in range(3,34,5):box((x,y,10.9),(.075,.075,6.2),iron,False)
for x in [3,9,15,21]:
    mesh('UtilityRun',(x,9.72,9.6),90)
    mesh('Extractor',(x,14.25,8.8),-90)
    dust((x,12,9.7),(6,4,3.5))
for x in [5,17,28]:hang(x,12,11.45,13.77,amber if x==17 else cold,3.35,radius=8)
for i,x in enumerate((5,17,28)):mark('Relay%d'%i,(x,12,11.38))
mesh(press+'WalkPanel',(34,12,8),scale=(2,1,1),key='Leaf')
a=box((36,12,7.87),(4,2,.26),key='Brittle')
a.static_mesh_component.set_visibility(False)
mark('Snap',(35.85,12,8))
mark('DropZone',(36,12,1.36))
for y in [10.96,13.04]:rail(34,y,38,y,8)
for y in [10.45,13.55]:
    box((36,y,7.61),(4.4,.15,.25))
# The failed span belongs to a continuous service route to the far motor room.
zone('04 Dispatch/Upper motor access')
for x in range(39,54,2):
    mesh(service+'Deck200',(x,12,8))
    for y in (10.96,13.04):mesh(service+'Rail200',(x,y,8))
block((46,12,7.88),(16,2,.24))
for y in (10.96,13.04):
    block((46,y,8.65),(16,.095,1.08))
    for x in (38.3,44,50,53.35):
        box((x,y,10.96),(.085,.085,6.08),iron,False)
        box((x,y,7.76),(.29,.29,.34),'M_Steel',False)
    box((45.88,y,7.8),(15.8,.17,.31),iron,False)
for x in (39.5,45.4,51.25):
    box((x,12,7.6),(.2,2.52,.23),iron,False)
    hang(x,12,11.38,13.9,cold if x<50 else amber,2.45,radius=6.9)
box((53.77,12,9.25),(.24,1.86,2.5),iron)
for y in (11.54,12.46):
    box((53.6,y,9.18),(.12,.87,2.31),'M_Steel')
    box((53.51,y,9.58),(.045,.5,.5),iron,False)
    box((53.48,y,9.58),(.04,.44,.42),tube,False)
    box((53.43,y,9.08),(.12,.56,.05),iron,False)
box((53.62,12,10.74),(.16,1.81,.28),iron,False)
sign('MOTOR ROOM',(53.51,12,10.74),180,.135,white)
point((52.2,12,10.1),amber,1.45,5)

# Short broken rivulets below the gutter mouths. Anchors are supplied by OpeningReclaim.
zone('01 Yard/Runoff')
for n in range(18):
    droplet=box((-2,0,-2),(.008,.009,.138),'/Game/Kits/Entry/M_Rain',False,key='Rill%d'%n)
    droplet.static_mesh_component.set_cast_shadow(False)
