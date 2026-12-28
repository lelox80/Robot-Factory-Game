"""West-yard dressing, in metres. Loaded last by OpeningFront.
All damage is scenery. Keep the throwing arc, ladder pivots and both doors clear.
"""
reclaim='/Game/Kits/Reclaim/M_'
scale_coat=reclaim+'Scale'
drab=reclaim+'Drab'
plane='/Engine/BasicShapes/Plane'
sphere='/Engine/BasicShapes/Sphere'
prng=random.Random(31071)
rand=prng.uniform


def card(name,centre,width,height,yaw=0,tilt=90):
    # Card U points up. Vegetation and glass were baked in this orientation.
    mesh(plane,centre,yaw,(height,width,1),pitch=tilt,material=reclaim+name)


def trailing(x,y,z,width,height,yaw=0,tilt=92):
    # Pin the cut end to the coping even on gently sloping screens.
    reach=height*.5*cos(radians(tilt))
    card('Ivy',(x-reach*cos(radians(yaw)),y-reach*sin(radians(yaw)),
                z-height*.5*sin(radians(tilt))),width,height,yaw,tilt)


def stain(x,y,length,width,yaw=0):
    card('Moss',(x,y,rand(.023,.026)),width,length,yaw,0)


def tussock(x,y,h,base=.016):
    bearing=rand(0,180)
    for i in range(2):
        height=h*rand(.83,1.14)
        card('Weed' if i else 'Sedge',(x,y,base+.486*height),
             height*rand(1.05,1.63),height,bearing+91*i,rand(78,101))


def seam(a,b,count,height,width=.11):
    for i in range(count):
        t=rand(0,1)
        x=a[0]+(b[0]-a[0])*t+rand(-width,width)
        y=a[1]+(b[1]-a[1])*t+rand(-width,width)
        h=height*rand(.31,1.35)
        tussock(x,y,h)
        if i%2==0:
            stain(x,y,rand(.52,1.06),rand(.29,.61),rand(0,180))


def tray(a,b,width=.17):
    # Three lengths of angle steel form an open rain trough.
    dx,dy=b[0]-a[0],b[1]-a[1]
    length=hypot(dx,dy)
    angle=degrees(atan2(dy,dx))
    centre=tuple((u+v)*.5 for u,v in zip(a,b))
    small(centre,(length,width,.038),scale_coat,angle)
    for side in (-1,1):
        inset=width*side*.47/length
        small((centre[0]-dy*inset,centre[1]+dx*inset,centre[2]+.057),
              (length,.029,.126),patina,angle)


# Override just the two exterior groups, preserving the original rail instances,
# collision boxes and the yellow handrails elsewhere in the works.
for group in ('03 Facade/Fire escape','01 Yard/Air plant'):
    old=(group,service+'Rail200',None,False)
    assert old in parts
    parts[group,service+'Rail200',patina,False].extend(parts.pop(old))


zone('01 Yard/Sheared cladding')
# Recess the remaining shutter 2.8 m inside the opening. It has a real lintel,
# ceiling, sill and returns, so the sky never shows through from the fire escape.
for y in (-9.975,-5.127):
    small((1.424,y,7.36),(2.969,.133,4.52),matte)
    small((-.147,y,7.36),(.287,.137,4.66),scale_coat)
for z in (5.106,9.614):
    small((1.424,-7.55,z),(2.973,4.96,.156),matte)
    small((-.126,-7.55,z),(.32,5.08,.121),iron)
small((2.836,-7.55,7.36),(.156,4.98,4.65),binder)
mesh('RibPanel',(2.755,-7.381,5.166),180,(1,1.029,1.174))
for y in (-9.16,-5.59):
    small((1.607,y,7.271),(.17,.18,4.36),scale_coat)
for z in (5.44,7.27,8.94):
    small((1.64,-7.55,z),(.21,4.75,.147),iron)
tube_run([(1.452,-5.145,8.647),(1.426,-7.04,8.599),
          (1.373,-7.556,8.328),(.921,-7.973,7.698)],.277,scale_coat)
tube_run([(.947,-7.962,7.72),(.889,-8.007,7.641)],.367,iron)
tube_run([(1.036,-7.735,8.143),(.373,-7.77,7.452),
          (.241,-7.69,6.392),(.36,-7.508,5.98)],.043,iron)
# The outer sheet peeled out in unequal strips along the corrugations.
def fold(y,z,segments,width):
    x=-.091
    for length,angle in segments:
        dx=cos(radians(angle))*length
        dz=sin(radians(angle))*length
        for offset in (-width*.38,width*.38):
            small((x+dx*.5-.026,y+offset,z+dz*.5),(length,.049,.103),scale_coat,0,angle)
        small((x+dx*.5,y,z+dz*.5),(length,width,.062),patina,0,angle)
        x+=dx
        z+=dz
    small((x,y,z),(.046,width,.084),scale_coat,0,segments[-1][1])


for i,(y,w,above,below) in enumerate((
        (-9.718,.446,1.645,.914),(-9.217,.513,.878,.742),
        (-8.752,.379,.485,.553),(-8.292,.492,.417,.218),
        (-7.82,.404,.239,.159),(-7.363,.481,.675,.123),
        (-6.866,.457,.318,.483),(-6.411,.392,.509,.58),
        (-5.893,.597,1.074,.943),(-5.355,.377,1.376,1.41))):
    fold(y,9.625,[(above,rand(-115,-91)),(above*.51,rand(-184,-128))],w)
    fold(y,5.108,[(below,rand(95,124)),(below*.72,rand(129,212))],w)
small((-.19,-8.483,6.179),(.145,3.456,.172),iron)
small((-.37,-8.81,6.72),(3.128,.134,.127),scale_coat,90,-32)
for y in (-9.768,-9.327,-8.767,-5.546):
    small((-.173,y,6.836),(.088,.09,3.41),iron)
for y in (-9.551,-9.047,-5.393):
    card('Glass',(-.181,y,7.244),.447,2.1)
for y,k in broken_lights:
    pos=y-2.42+.69*k
    card('Glass',(-.328,pos,11.8),.611,1.77,0,90 if k%2 else -90)
    small((-.342,pos,10.928),(.17,.622,.073),scale_coat)
    if k%2:
        small((-.377,pos+.298,11.945),(.072,.048,1.444),iron,pitch=-6)
# Only fracture the top of the watch window. Leave its sightline intact.
card('Glass',(-.014,2.813,2.535),.621,.258)
card('Glass',(-.018,3.952,2.535),1.509,.258,0,-90)
card('Glass',(-.016,2.805,1.724),.61,1.189)
# Loose plating below the missing bay. One strip still hangs from its last rivet.
for x,y,a,length in ((-.945,-8.149,14,1.788),(-.713,-6.221,-19,1.46),(-1.466,-8.907,-72,.87)):
    small((x,y,.073),(length,.414,.048),patina,a,1.4)
    for dy in (-.127,.124):
        small((x-sin(radians(a))*dy,y+cos(radians(a))*dy,.104),(length,.047,.061),scale_coat,a,1.4)
small((-.637,-8.113,4.344),(1.899,.51,.077),patina,180,-54)
for y in (-8.321,-7.901):
    small((-.657,y,4.356),(1.899,.05,.101),scale_coat,180,-54)
tube_run([(-.163,-9.836,7.471),(-.654,-9.628,5.057),(-.982,-9.137,4.175),
          (-1.096,-8.806,3.874),(-1.192,-8.148,3.557)],.061,iron)

# Existing dark roof edges carry broken downpipes. The animation uses just the
# outlet markers, all over concrete at z .022. Nothing here carries collision.
zone('01 Yard/Damaged drainage')
tray((-3.291,3.253,3.87),(-3.291,-2.62,3.87))
tray((-3.291,-3.186,3.87),(-3.291,-2.62,3.87))
tube_run([(-3.291,-2.62,3.864),(-3.291,-2.62,3.719),
          (-3.46,-2.62,3.582),(-3.46,-2.62,3.54)],.152,scale_coat)
tray((-13.528,-11.63,8.406),(-.452,-11.63,8.406))
tube_run([(-9.162,-11.63,8.427),(-9.162,-11.384,8.087),
          (-9.162,-11.372,5.645),(-9.45,-11.03,5.158),(-9.45,-11.03,5.08)],.168,scale_coat)
tube_run([(-9.168,-11.371,4.737),(-9.168,-11.385,.37),(-9.291,-11.182,.203)],.173,patina)
for z in (2.216,4.137,6.455):
    small((-9.16,-11.507,z),(.235,.332,.078),iron)
tray((-7.551,9.566,3.52),(-.43,9.566,3.52))
tube_run([(-7.527,9.566,3.52),(-7.527,9.566,3.33),(-7.777,9.143,3.169),
          (-7.82,9.079,3.02)],.139,scale_coat)
for i,(x,y,z) in enumerate(((-3.46,-2.62,3.54),(-9.45,-11.03,5.08),(-7.82,9.079,3.02))):
    mark('Runoff%d'%i,(x,y,z))
    tube_run([(x,y,z+.048),(x,y,z+.004)],.178,iron)
    stain(x-.21,y+.092,1.16,.71,45)
    tussock(x-.189,y-.224,.243)
    tussock(x+.168,y+.274,.341)

zone('01 Yard/Transport detail')
# Portraits of the last pickup. An olive trestle faces incoming transport.
def trestle(x,y,angle):
    ux,uy=cos(radians(angle)),sin(radians(angle))
    def p(depth,along,z):
        return x+ux*depth-uy*along,y+uy*depth+ux*along,z
    for side in (-1,1):
        for lean in (-1,1):
            small(p(lean*.24,side*.737,.741),(1.552,.092,.079),drab,angle,90+lean*18)
        small(p(0,side*.737,.479),(.686,.044,.051),scale_coat,angle)
        tube_run([p(0,side*.737-.103,1.436),p(0,side*.737+.103,1.436)],.063,patina)
    small(p(-.185,0,.446),(.119,1.937,.207),drab,angle)
    small(p(.388,0,.327),(.086,1.823,.112),iron,angle)
    small(p(.27,0,1.041),(.093,1.801,.934),drab,angle)
    # This two-to-one stencil uses the same full-face plane UV as Gate.
    face=actor(u.StaticMeshActor,'Army motor pool',p(.322,0,1.041),angle-90)
    face.set_actor_rotation(R(yaw=angle-90,roll=90),False)
    face.set_actor_scale3d(V(1.71,.855,1))
    setmesh(face.static_mesh_component,plane,reclaim+'Army',False)
    for d in (-.69,-.586,.586,.69):
        small(p(.322,d,.52),(.021,.06,.073),pale,angle)
    block(p(0,0,.743),(.897,1.89,1.486),angle)


def case(x,y,angle,open_lid):
    a=radians(angle)
    def p(dx,dy,z):
        return (x+dx*cos(a)-dy*sin(a),y+dx*sin(a)+dy*cos(a),z)
    small(p(0,0,.191),(.535,.975,.345),drab,angle)
    for dx in (-.239,.239):
        for dy in (-.461,.461):
            small(p(dx,dy,.214),(.086,.08,.421),iron,angle)
    for dy in (-.34,.34):
        small(p(0,dy,.185),(.564,.057,.341),scale_coat,angle)
        small(p(-.311,dy,.328),(.056,.076,.143),patina,angle)
    small(p(0,0,.368),(.57,.991,.046),iron,angle)
    if open_lid:
        small(p(.354,0,.651),(.57,.99,.063),drab,angle,72)
        small(p(.306,0,.671),(.49,.893,.027),iron,angle,72)
        for k in range(3):
            small(p(0,.271*(k-1),.406),(.42,.217,.092),drab if k else binder,angle)
    else:
        small(p(0,0,.423),(.54,.982,.071),drab,angle)
        for dy in (-.34,.34):
            small(p(0,dy,.455),(.57,.047,.021),scale_coat,angle)
    block(p(.031,0,.236),(.668,1.016,.466),angle)


def helmet(x,y,z):
    # Shallow brim, rolled edge and buckled chin strap loop.
    mesh(sphere,(x,y,z+.03),23,(.334,.287,.063),material=iron)
    mesh(sphere,(x,y,z+.051),23,(.341,.293,.059),material=drab)
    mesh(sphere,(x,y,z+.059),23,(.311,.261,.232),material=drab)
    mesh(sphere,(x,y,z+.085),23,(.316,.267,.046),material=iron)
    tube_run([(x-.087,y-.11,z+.06),(x-.196,y-.149,z+.017),
              (x-.263,y-.077,z+.013),(x-.243,y+.006,z+.016),
              (x-.113,y+.064,z+.037)],.022,binder)
    small((x-.251,y-.072,z+.018),(.021,.038,.019),patina,17)


def stretcher(x,y,angle):
    a=radians(angle)
    def p(dx,dy,z):
        return x+dx*cos(a)-dy*sin(a),y+dx*sin(a)+dy*cos(a),z
    for side in (-1,1):
        for j in (-1,1):
            small(p(side*.691,j*.212,.155),(.355,.048,.048),drab,angle,90+22*side)
            tube_run([p(side*.938,j*.324,.304),p(side*1.126,j*.324,.304)],.06,binder)
        tube_run([p(-.993,side*.324,.304),p(.993,side*.324,.304)],.049,patina)
    small(p(0,0,.285),(1.904,.617,.041),drab,angle)
    for dx in (-.637,-.172,.427):
        small(p(dx,0,.324),(.063,.684,.019),binder,angle)
        small(p(dx,.056,.346),(.083,.084,.024),patina,angle)
    mesh(sphere,p(.753,0,.365),angle,(.347,.498,.133),material=drab)
    block(p(0,0,.164),(2.14,.706,.328),angle)


trestle(-11.82,-4.571,163)
case(-11.617,-6.609,171,True)
case(-12.818,-6.013,155,False)
helmet(-12.826,-6.047,.465)
helmet(-12.324,-5.736,.039)
stretcher(-10.079,-5.674,21)
# A collapsible floodlight was abandoned with its battery case open.
for a in (13,133,253):
    tube_run([(-10.671,-7.247,.74),
              (-10.671+.424*cos(radians(a)),-7.247+.424*sin(radians(a)),.067)],.037,drab)
tube_run([(-10.671,-7.247,.14),(-10.671,-7.247,2.214)],.058,patina)
small((-10.671,-7.247,2.134),(.072,.78,.073),drab,-9)
for i in (-1,1):
    x,y=-10.671+i*.049,-7.247+i*.29
    small((x,y,2.32),(.259,.437,.316),drab,165,14)
    small((x-.123,y+.034,2.353),(.018,.355,.234),patina,165,14)
    small((x-.148,y+.04,2.471),(.145,.461,.037),iron,165,14)
    for j in (-1,0,1):
        small((x-.134+j*.025,y+.038+j*.088,2.363),(.027,.013,.254),iron,165,14)
block((-10.671,-7.247,1.118),(.41,.437,2.236))
tube_run([(-10.724,-7.24,2.111),(-10.855,-7.128,1.124),(-10.882,-7.166,.154),
          (-11.113,-7.118,.054),(-11.745,-6.877,.035),(-11.745,-6.628,.376)],.024,binder)
# Damp manifest sheets with smudged lines and torn tape, scattered towards the gate.
for x,y,a in ((-9.83,-5.12,12),(-10.019,-4.834,27),(-10.304,-4.195,116),
              (-8.01,-3.324,-46),(-7.3,-2.433,23),(-6.411,-2.136,74),(-5.726,-1.303,147)):
    small((x,y,.031),(.304,.215,.005),paper,a)
    for j in (-.071,-.034,.003,.04,.077):
        small((x+j*cos(radians(a)),y+j*sin(radians(a)),.034),
              (.007 if j!=-.071 else .024,rand(.085,.18),.002),iron,a)


zone('01 Yard/Verge')
# Tussocks have two independently leaning cards, with less density in the lane.
for start,end,n,h in (
        ((-19.71,-4.931),(-17.48,-4.709),12,.583),
        ((-15.67,-4.644),(-15.251,-6.281),8,.446),
        ((-19.293,-7.37),(-15.921,-7.133),11,.643),
        ((-13.51,-3.826),(-11.825,-4.289),7,.446),
        ((-9.636,-5.727),(-11.672,-7.637),10,.524),
        ((-10.747,-6.48),(-11.651,-6.762),5,.271),
        ((-13.349,-11.375),(-8.749,-11.39),19,.71),
        ((-5.022,-11.467),(-1.021,-11.304),18,.652),
        ((-.696,-10.98),(-.612,-4.515),26,.73),
        ((-.551,-4.375),(-.448,-2.858),8,.321),
        ((-.326,2.174),(-.321,3.713),8,.326),
        ((-.517,4.866),(-.76,8.243),16,.672),
        ((-2.517,9.3),(-7.537,9.112),23,.789),
        ((-7.888,10.05),(-8.139,16.371),14,.622),
        ((-4.478,8.593),(-5.621,7.808),8,.342),
        ((-12.147,4.155),(-12.856,3.965),4,.383),
        ((-8.732,7.718),(-11.877,6.859),9,.347),
        ((-18.978,3.304),(-16.233,3.461),11,.413),
        ((-22.802,3.396),(-21.29,3.081),7,.246),
        ((-19.417,-11.806),(-16.78,-10.394),9,.392)):
    seam(start,end,n,h)
for x,y,z in ((-3.201,-1.893,3.98),(-3.064,-2.632,3.98),(-.841,-3.052,3.981),
              (-3.144,2.851,3.98),(-3.017,2.19,3.98),(-.365,-5.14,5.189),
              (-7.296,10.116,3.691),(-6.746,10.049,3.691)):
    tussock(x,y,rand(.23,.492),z)
for x,y,w,h in ((-.312,-3.074,1.05,2.28),(-.307,-9.518,2.05,3.55),
                (-.323,-7.066,1.596,3.41),(-.296,4.962,1.24,2.61),(-.342,7.573,2.29,4.491)):
    card('Moss',(x,y,h*.365),w,h,0,90)
for x,y,z,w,h,bearing in (
        (-3.393,-2.45,3.923,1.538,1.65,0),(-3.406,-1.308,3.923,1.081,.581,0),
        (-3.391,.182,3.911,1.362,.641,0),(-3.388,2.527,3.932,1.723,1.306,0),
        (-3.185,-3.251,3.976,1.27,1.56,90),(-2.024,-3.251,3.967,1.699,.971,90),
        (-.756,-9.109,9.626,2.35,3.047,0),(-.413,-6.219,9.618,1.96,1.685,0),
        (-.374,-8.89,5.182,1.613,2.214,0),(-.387,-5.74,5.174,1.503,2.153,0),
        (-1.112,-3.726,9.84,1.097,1.339,0),(-1.118,4.048,9.814,.82,1.49,0),
        (-.884,-4.932,15.647,3.77,3.256,0),(-.917,-2.38,15.63,2.465,1.754,0),
        (-.897,6.871,15.502,2.632,4.623,0),(-.372,-3.24,10.801,1.629,1.279,0),
        (-11.821,-11.586,8.452,3.183,2.971,-90),(-9.943,-11.59,8.451,1.326,1.58,-90),
        (-7.226,-11.59,8.48,2.61,1.567,-90),(-3.444,-11.575,8.457,3.31,3.713,-90),
        (-7.572,-11.555,3.711,1.613,.735,-90),(-10.364,-11.561,3.693,2.238,2.533,-90),
        (-2.776,-11.549,3.693,3.576,1.71,-90),(-13.794,-12.883,8.477,2.222,3.517,0),
        (-7.751,11.027,3.599,2.71,2.412,0),(-7.768,14.61,3.599,2.084,1.295,0),
        (-6.22,9.471,3.61,2.811,2.382,90),(-4.254,9.472,3.604,1.49,.918,90),
        (-2.022,9.468,3.616,1.418,1.721,90),(-3.164,7.227,4.039,1.651,2.279,0),
        (-3.201,10.834,4.027,2.117,1.237,0)):
    trailing(x,y,z,w,h,bearing,rand(86.7,89.1))
for x,y,a in ((-16.666,-3.96,7),(-11.13,-4.12,-6),(-14.087,3.755,1),
              (-9.704,3.867,-7),(-5.411,3.075,21),(-5.13,-3.211,-5),(-2.59,-4.928,37)):
    stain(x,y,rand(1.451,3.358),rand(.489,1.212),a)
    for j in (-1,1):
        tussock(x+.397*j,y+.187*j,rand(.093,.235))

# Cold skylight on wet sheared surfaces and the unpowered transport detail.
zone('01 Yard/Storm')
point((-3.479,-7.121,8.112),(.46,.59,.65),.683,7.787)
point((-13.437,-4.37,3.285),(.48,.58,.64),.416,6.356)
