"""Old packing, hold inspection, dormant Type A inventory and transfer throat."""
# Share the physical inspection desk with the transfer desk inside Hold.
packing=root/'Tools'/'OpeningPacking.py'
exec(compile(packing.read_text(encoding='utf-8-sig'),str(packing),'exec'),globals())

iron=dp_trim  # Whole surfaces need steel rather than the ServiceAccess UV atlas.
zone('05 Goods in/Inspection')
floor(54,66,9,22,0)
floor(54,66,9,22,6,'M_Steel')
for y in [9,22]:wall(54,y,66,y,0,6)
for x in [55.6,58.8,62]:
    mesh('Cargo',(x,10,0),solid=True)
    mesh('Cargo',(x,10,1.16))
    mesh('Cargo',(x,20.8,0),solid=True)
mesh('UtilityRun',(60,9.15,3.72),90)
mesh('Trolley',(58,13,0),25,solid=True)
hang(59,15.2,4.6,5.8,amber,3.5,radius=8)
prop('Tin',(55.6,10,2.4))
dust((61,15,2),(9,9,3.6))
# A sealed pair of sliding panels. Skin, seam and rollers move with each door.
def freight_pair(prefix,x,mid,span,height):
    half=span*.5
    for side in (-1,1):
        key=prefix+('L' if side<0 else 'R')
        y=mid+side*half*.5
        box((x,y,height*.5),(.17,half-.006,height),'M_Wall',True,key=key)
        detail=[]
        for z in (.23,height-.21):
            detail.append((.113,0,z,.075,half-.03,.29,'M_Steel'))
        for offset in (-1,1):
            detail.append((.109,offset*(half*.5-.056),height*.5,.087,.092,height-.02,iron))
        for i in range(4):
            detail.append((.12,0,.62+(height-1.28)*i/3,.07,half-.20,.082,'M_Steel'))
        detail.append((.161,-side*(half*.5-.075),height*.52,.06,.085,.96,'/Game/Kits/Entry/M_Cable'))
        for k,(dx,dy,z,d,w,h,m) in enumerate(detail):
            box((x-dx,y+dy,z),(d,w,h),m,False,key=key+str(k))
        mark(key+'Stop',(x,y+side*(half+.13),height*.5))
        edge=mid+side*(half+.17)
        box((x-.04,edge,height*.5),(.5,.32,height),iron)
        box((x-.305,edge,height*.5),(.046,.18,height-.08),'M_Steel',False)
        box((x-.19,edge,height-.52),(.35,.25,.12),tube,False)
        mesh('UtilityRun',(x-.14,edge+side*3.18,height+.37),180,scale=(1,.87,.61))
    # A retaining pocket protects people alongside the sliding leaves.
    for sign_y in (-1,1):
        cy=mid+sign_y*(half*1.5+.18)
        box((x-.31,cy,height*.5),(.088,half+.15,height), 'M_Steel')
        for z in (.22,height-.22):
            box((x-.385,cy,z),(.076,half+.20,.125),iron,False)
    box((x-.04,mid,height+.16),(.54,span*2+.7,.27),iron,False)
    box((x-.331,mid,height+.17),(.11,span+.89,.16),'M_Steel',False)
    box((x,mid,.012),(.38,span,.019),iron,False)

split(66,-4,28,16,16,4.42,0,3.72)
freight_pair('Seal',65.66,16,4.21,3.70)
# Bolt the station to the fixed steel pocket on the left jamb. Its back
# touches the pocket skin at X=65.306, clear of the moving leaf behind it.
box((65.226,13.21,1.25),(.16,.68,1.04),dp_steel)
box((65.12,13.21,1.25),(.052,.605,.976),iron,False)
box((65.07,13.21,1.164),(.048,.48,.514),dp_steel,False)
sign('OPEN',(65.079,13.21,1.571),180,.119,amber)
for y in (12.938,13.482):
    for z in (.818,1.686):
        mesh('/Engine/BasicShapes/Cylinder',(65.086,y,z),scale=(.034,.034,.022),material=dp_steel,pitch=90)
    box((65.072,y,1.18),(.077,.043,.55),dp_hazard,False)
for d,x,w,m in ((.346,65.042,.029,iron),(.284,65.016,.031,dp_buff)):
    mesh('/Engine/BasicShapes/Cylinder',(x,13.21,1.18),scale=(d,d,w),material=m,pitch=90)
mesh('/Engine/BasicShapes/Cylinder',(64.97,13.21,1.18),180,(.194,.194,.113),False,'HoldControl',dp_hazard,pitch=90)
box((65.156,13.21,1.789),(.30,.70,.043),dp_steel,False)
for z in (.815,.858):box((65.085,13.21,z),(.024,.37,.017),dp_steel,False)
dp_pipe((65.24,13.21,1.79),(65.24,13.21,3.8),.048,iron)
for z in (2.07,3.43):box((65.24,13.21,z),(.14,.11,.061),dp_steel,False)
point((64.29,13.54,2.14),amber,1.31,3.8)
mark('Vent',(65.62,16,.20))
# Translucent eddies along each pressure jet. Resting planes are hidden.
for i in range(10):
    puff=mesh('/Engine/BasicShapes/Plane',(65.36,16,.2),key='Steam%d'%i,
              material='/Game/Kits/Entry/M_Vapour')
    puff.static_mesh_component.set_cast_shadow(False)
    puff.set_actor_hidden_in_game(True)
mark('ControlStand',(63.45,13.6,0))
for y in (14.2,17.8):
    box((65.37,y,.12),(.30,.25,.22),'M_Steel',False)
    mesh('/Engine/BasicShapes/Cylinder',(65.19,y,.12),scale=(.14,.14,.12),material=iron,pitch=90)
lamp((68.45,16,4.8),(.55,.82,.97),5.4,8.4,36,180,-51)

box((65.13,16,4.32),(.12,4.10,.65),iron,False)
sign('UNIT STORAGE',(65.05,16,4.32),180,.37,cold)
point((64.21,16.75,4.22),(.44,.67,.83),1.35,4.9)
stage(4,(60.35,15.95,0),-6)

zone('06 Hold/Roof lattice')
floor(66,108,-4,28,0)
floor(66,108,-4,28,16,'M_Steel')
for y in [-4,28]:wall(66,y,108,y,0,16)
for x in [68,80,92,104]:
    for y in [1.32,12,22.68]:
        mesh('Truss1200',(x,y,14.02),90,(.89,1,1))
    for y in [-3.34,27.34]:
        for z in [0,6,12]:mesh('Pier600',(x,y,z),scale=(1,1,1 if z<12 else .4),solid=True)
for y in [0,6,12,18,24]:
    mesh('UtilityRun',(66.13,y,6))
    mesh('Extractor',(107.86,y,7.4),180)
for y in [-.5,10.6,20.6]:
    box((87,y,13.78),(41.8,.26,.4),solid=False)
zone('06 Hold/Waiting for shipment')
joints=json.loads((root/'ProductionContinues/Content/RobotMotion/patrol.json').read_text())['cycles'][0][0]
def socket(joint,top=False):
    b=asset('/Game/Breach/SM_A_'+joint).get_bounds()
    return b.origin.x*.01,b.origin.y*.01,(b.origin.z+(1 if top else -1)*b.box_extent.z)*.01

neck=socket('Neck')
def sentry(x,y,face,lean=0,turn=0,missing=''):
    # Breach meshes face local +Y and share a floor pivot. Compensate for
    # that pivot so a bent neck stays seated on the spine.
    yaw=face-90
    def at(a,b,c):
        t=radians(yaw)
        return x+a*cos(t)-b*sin(t),y+a*sin(t)+b*cos(t),.01+c
    base=at(0,0,0)
    if lean or turn:
        a,b,c=neck
        p,t=radians(lean),radians(turn)
        u=a*cos(p)-c*sin(p)
        offset=at(a-u*cos(t)+b*sin(t),b-u*sin(t)-b*cos(t),c-a*sin(p)-c*cos(p))
    side='Left' if missing.startswith('Left') else 'Right'
    for joint in joints:
        if missing and joint in (missing,side+'ForeArm',side+'Hand'):continue
        bent=(lean or turn) and joint in ('Neck','Head')
        mesh('/Game/Breach/SM_A_'+joint,offset if bent else base,
             yaw+turn if bent else yaw,pitch=lean if bent else 0)
    if missing:
        # A sheared actuator and a short loose lead at the remaining socket.
        a,b,c=socket(missing,True)
        s=1 if a>0 else -1
        dp_pipe(at(a,b,c+.02),at(a,b,c-.085),.083,iron)
        dp_pipe(at(a,b,c-.07),at(a+s*.046,b+.04,c-.19),.022,dp_hazard)
        dp_pipe(at(a+s*.046,b+.04,c-.19),at(a+s*.04,b+.03,c-.29),.021,iron)
    block((x,y,.94),(.64,.74,1.86),face)
    dock(x,y,face)

def dock(x,y,face):
    a=radians(face)
    box((x,y,.005),(.80,.89,.01),iron,False,face)
    for side in (-.34,.34):
        box((x+.28*cos(a)-side*sin(a),y+.28*sin(a)+side*cos(a),.013),
            (.17,.048,.007),dp_hazard,False,face)

# Identical docking pitches across the entire floor. An empty berth has
# exactly the same plate as an occupied one. Each rank has several gaps
# left by previous withdrawals, so no single lane runs from gate to desk.
# Each entry lists the vacant slot numbers in that rank, south to north.
vacancies=[
    (6,11),    (6,9,11),  (8,11),    (5,8,12), (5,8,12),
    (8,11),    (6,8,11),  (6,8,12),  (6,10,12),(7,10,12),
    (7,10),    (6,10,12), (6,10,12), (5,10),   (5,9,12),
    (6,9,12),  (6,9,11),  (5,9,11),  (5,9,12), (7,12),
]
# Lean and turn about the neck socket, with selected missing actuators.
damage={
    (0,10):(-16,23), (0,12):(32,-17,'LeftForeArm'), (1,8):(4,-31),
    (1,12):(0,0,'RightArm'), (2,7):(-34,18), (2,10):(-8,28),
    (3,9):(21,37,'LeftArm'), (4,7):(-23,-14), (4,11):(-9,48),
    (5,6):(0,0,'LeftForeArm'), (5,9):(-37,-24), (6,7):(13,-36),
    (7,9):(6,23), (8,8):(-27,19,'RightForeArm'), (8,11):(17,-41),
    (9,9):(-22,-11), (10,6):(30,-16), (10,11):(0,0,'LeftArm'),
    (11,3):(-17,7), (11,9):(8,-12,'RightArm'), (12,11):(-4,-35),
    (13,9):(28,21), (14,8):(13,8,'RightArm'), (15,10):(-31,27),
    (16,8):(4,24), (16,12):(-17,15,'LeftForeArm'), (17,10):(29,-32),
    (18,6):(-14,4), (18,10):(15,26), (19,5):(-26,15,'LeftArm'),
}
for col,empty in enumerate(vacancies):
    face=0 if col%2 else 180
    x=68.4+col*2
    # The first full rank beyond the freight rack extends to the live unit.
    # Leave only its dock here. Guard0 supplies the articulated body.
    first=0 if col==11 else (3 if col>11 else 4)
    for slot in range(first,14):
        y=4.35+slot*1.06
        if slot in empty or (col,slot)==(11,0):
            dock(x,y,face)
        else:
            sentry(x,y,face,*damage.get((col,slot),()))
path(0,[(90.4,4.35,0),(99.1,5.05,0),(106,3,0),(116,3,0),(121.5,3,0),
        (128,3,3),(134,3,6),(136,3,6),(140,3,6)])

# Freight racks run along the two outside edges of the stock. They close
# perimeter shortcuts without steering the player through the inventory.
for x in (68.5,71,73.5,80.8,83.3,90.4,92.9,95.4,97.9,100.4,102.9,105.4):
    for y in (-1.25,22.64,24.09):
        mesh('Cargo',(x,y,0),solid=True)
        if y!=22.64:mesh('Cargo',(x,y,1.16),solid=True)
for y,hi in ((6.78,89.83),(19.94,107.82)):
    lo=66.18
    length=hi-lo
    n=ceil(length/2.5)
    for k in range(n):
        x=lo+(k+.5)*length/n
        for z in (.15,1.42):
            mesh('Cargo',(x,y,z),scale=((length/n-.17)/1.6,1.72,1))
            box((x,y,z-.09),(length/n,1.96,.16),iron,False)
        for side in (-.97,.97):
            box((x-length/(2*n),y+side,1.53),(.09,.09,3.06),'M_Steel',False)
            box((x,y+side,2.8),(length/n,.09,.14),'M_Steel',False)
    block(((lo+hi)*.5,y,1.4),(length,2,2.8))
    for side in (-.97,.97):box((hi,y+side,1.53),(.09,.09,3.06),'M_Steel',False)
for x in (70,76,82,88,94,100,106):
    box((x,12,3.56),(.065,27,.09),iron,False)
    for y in (-1,11,25):box((x,y,8.8),(.023,.023,10.4),iron,False)
hold_turns=[(73.4,16.01),(73.4,12.83),(83.4,12.83),(83.4,14.95),
            (95.4,14.95),(95.4,13.89),(105.45,13.89)]
for i,(x,y) in enumerate(hold_turns):
    mark('Aisle%d'%i,(x,y,0))
for x in (73,87,101):
    for y in (3,16):
        dust((x,y,2.8),(10,7,5.3))
    hang(x,15.9,8.2,13.6,cold,5.6,radius=16,angle=31,shadow=x==73)
    point((x,16,3.4),mint,1.1,10)
hang(77.55,11,5.25,13.6,cold,3.3,radius=8,angle=35)
hang(93.7,4.65,6.6,13.6,cold,3.5,radius=12,angle=33)
for x in [74,94]:hang(x,24,7.8,13.6,mint,3,radius=15,angle=37)
for x in (81,95):
    point((x,9,2.3),cold,.55,8)
    point((x,22,2.3),cold,.45,8)
sign('BATCH 016  /  HOLD',(107.67,17,5.1),180,.68,white)
sign('<   TRANSFER',(107.68,16,3.8),180,.52,amber)
point((105,16,4),amber,2.1,6)
for x in [70,84,98]:
    sign('0%d'%(1+(x-70)//14),(x,16,4.78),180,.62,white)
    box((x+.08,16,4.8),(.1,1.64,.94),solid=False)
    box((x,16,9.57),(.034,.034,8.67),solid=False)
zone('06 Hold/Release')
split(108,-4,28,16,3,3.6)
stage(5,(105.15,5.55,0),-1)
freight_pair('Transfer',107.68,3,3.38,3.59)
inspection_pair((106.54,5.95,0),0,'TransferScreen0','TransferScreen1')
plaque('Transfer',(107.63,3,5.17),180,4.8)
box((107.17,5.94,2.35),(.19,2.52,.62),dp_trim,False)
sign('TRANSFER  /  07',(107.03,5.94,2.34),180,.21,white)
lamp((105.87,5.2,5.9),amber,6.6,8,39,15,-59,True)
point((106.5,3.16,2.8),amber,1.73,6)
zone('07 Transfer/Fire escape')
floor(108,138,-2,8,0)
floor(108,138,-2,8,12,'M_Steel')
for y in [-2,8]:wall(108,y,138,y,0,12)
for x in [111,117,123,129,135]:
    mesh('UtilityRun',(x,-1.84,4.33),90)
    mesh('UtilityRun',(x,7.84,6.6),-90)
    mesh('Cargo',(x,-.52,0),solid=True)
    mesh('Trolley',(x,6.28,0),solid=True)
stairs(122,134,3,3.1,0,6)
floor(134,138,1.38,4.62,6,'M_Steel')
for y in (1.42,4.58):rail(134,y,138,y,6)
for x,z in [(112,5),(122,7),(135,10.4)]:
    hang(x,3,z,11.78,amber if x==122 else mint,5.7,radius=11)
    dust((x,3,z-2.36),(6,4,4))
split(138,-2,8,12,3,2.94,6,3.4)
box((138,3,7.7),(.18,2.88,3.4),key='FireDoor')
sign('DISPATCH CONTROL',(137.73,3,9.78),180,.34,mint)
zone('07 Transfer/Dispatch control')
floor(138,144,-2,8,6)
floor(138,144,-2,8,11,'M_Steel')
for y in [-2,8]:wall(138,y,144,y,6,5)
for y in [0,1.3,5,6.3]:
    mesh('/Game/Kits/Field/ToolCabinet',(141,y,6),180,solid=True)
    box((141,y,7.2),(.46,.79,.69))
    box((140.758,y,7.2),(.022,.68,.54),iron,False)
supply(142.8,5.8,6)
prop('Tin',(141.2,6.8,6.86))
locker(138.65,6,6,0)
point((141,3,8.8),mint,1.5,6)
split(144,-14,30,24,3,4,6,3.4)
plaque('HighBay',(143.75,3,10.04),180,2.6)
stage(6,(139.74,3,6))
mark('Refuge',(140,3,6))

# Foot-level route for the optional continuous movement regression.
# Normal play never reads the Walk or Tap series.
zone('00 System/Traversal checks')
for index,(x,y,z,action) in enumerate([
    (-3.19,0,0,'Brace'),(-2.61,0,0,'Cart'),(-3,-2.12,0,''),(-1.43,-2.12,0,'Check'),
    (-1.43,-9.20,0,''),(-7.01,-9.20,0,''),(-7.01,-10.65,0,'Annex'),(-7.01,-15.65,.035,''),(-1.377,-15.65,.035,''),
    (-1.377,-17.35,.035,'Fuse'),(-1.377,-15.65,.035,''),(-7.01,-15.65,.035,''),(-7.01,-9.20,0,''),
    (-1.43,-9.20,0,''),(-1.43,-2.12,0,'Shutter'),(-2.2,0,0,'Porch'),
    (3,-1,0,''),(1.54,0,0,''),(1.54,3.95,0,''),(1.54,0,0,''),(-4.14,0,0,''),
    (-8.6,2.1,0,'Approach'),(-8.6,3.75,0,'Collect'),(-8.6,5.4,0,'Cast'),
    (-4.09,5.4,0,'Climb'),(-2.25,8.00,4,'Jump'),(-2.60,16.01,4,'Climb'),
    (-1.32,17.74,9.16,''),(-1.32,15.94,9.16,''),(-.83,15.22,9.16,''),(-.83,12,9.16,''),
    (2.15,12,8,'Roof'),(36,12,8,'Fall'),
    (36,16,0,''),(47.4,16,0,''),(47.4,17.68,0,''),(50.5,17.68,0,''),
    (50.5,10.15,3.2,''),(50.5,5.45,3.2,'Use'),(52.62,7.36,3.2,'Use'),
    (50.5,8,3.2,''),(50.5,10.15,3.2,''),(50.5,17.68,0,''),
    (52.78,17.68,0,''),(52.78,16,0,''),(60.35,16,0,''),(63.45,13.6,0,'Gate'),(63.45,16,0,''),
    *((x,y,0,'') for x,y in hold_turns),
    (105.44,5.53,0,'Console'),(106,3,0,''),(121.5,3,0,''),(135,3,6,''),(139.39,3.69,6,'Seal'),(140,3,6,''),
    (148.25,3,6,''),(148.25,10.5,6,''),(162.4,10.5,0,''),
    (164.2,10.5,0,''),(164.2,5.9,0,''),(192.5,5.9,0,''),
    (193.58,6.5,0,''),(205.1,6.5,3.5,''),(205.1,3.2,3.5,'Use'),
    (205.1,6.5,3.5,''),(193.58,6.5,0,''),(192.5,5.9,0,''),
    (166.5,5.9,0,''),(166.5,-17.5,0,'End')]):
    a=mark('Walk%d'%index,(x,y,z))
    if action in ('Approach','Collect','Cast','Roof','Shutter','Fuse','Brace','Cart','Porch'):
        mark('Check'+action,(x,y,z))
    if action:a.set_editor_property('tags',['OpeningAuthor','Kit_Walk%d'%index,'Tap'+action])
