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
# Stand back from the moving leaves. The gate can be seen over the low local control.
for y in (14.02,14.57):
    box((62.76,y,.64),(.18,.12,1.28),iron)
    box((62.76,y,.09),(.52,.25,.18),'M_Steel')
box((62.73,14.295,.96),(.29,.92,1.22),'M_Steel')
box((62.536,14.295,1.491),(.13,.89,.24),iron,False)
sign('OPEN',(62.451,14.295,1.49),180,.146,amber)
# Recessed push-button station. No electrical service cabinet at the gate.
box((62.535,14.295,1.043),(.127,.826,.600),dp_steel,False)
box((62.448,14.295,1.043),(.063,.681,.494),iron,False)
for y in (13.921,14.669):
    box((62.476,y,1.015),(.138,.072,.67),dp_hazard,False)
    for z in (.825,1.24):
        mesh('/Engine/BasicShapes/Cylinder',(62.396,y,z),scale=(.042,.042,.019),material=iron,pitch=90)
for d,x,w,m in ((.332,62.396,.052,dp_steel),(.276,62.348,.066,dp_trim),(.226,62.312,.029,dp_buff)):
    mesh('/Engine/BasicShapes/Cylinder',(x,14.295,1.065),scale=(d,d,w),material=m,pitch=90)
mesh('/Engine/BasicShapes/Cylinder',(62.251,14.295,1.065),180,(.194,.194,.113),False,'HoldControl',dp_hazard,pitch=90)
for y in (14.018,14.572):
    box((62.408,y,1.063),(.028,.035,.28),dp_steel,False)
    for i in range(3):box((62.377,y,.984+.08*i),(.038,.044,.027),dp_buff,False)
box((62.549,14.295,1.631),(.44,1,.081),dp_steel,False)
for y in (13.859,14.731):box((62.555,y,1.521),(.355,.068,.15),iron,False)
for i in range(4):box((62.563,14.295,.48+i*.048),(.058,.647,.022),iron,False)
point((61.64,14.38,1.96),amber,1.31,3.8)
box((64.29,14.02,.024),(3.02,.12,.046),iron,False)
mark('Vent',(65.62,16,.20))
# Translucent eddies along each pressure jet. Resting planes are hidden.
for i in range(10):
    puff=mesh('/Engine/BasicShapes/Plane',(65.36,16,.2),key='Steam%d'%i,
              material='/Game/Kits/Entry/M_Vapour')
    puff.static_mesh_component.set_cast_shadow(False)
    puff.set_actor_hidden_in_game(True)
mark('ControlStand',(61.12,14.9,0))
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

def rank(start,end,face,count,damage=None):
    # Damage is assigned to individual slots, including the first units
    # revealed at a corner. Other ranks keep their factory alignment.
    for i in range(count):
        t=i/(count-1)
        x,y=(a+(b-a)*t for a,b in zip(start,end))
        sentry(x,y,face,*(damage or {}).get(i,()))

# Opposing banks leave 1.4 m clear. The freight racks close the perimeter
# shortcuts, while the openings themselves are edged entirely by Type As.
rank((68,14.98),(73.33,14.98),90,6,{2:(-16,23),5:(32,-17,'LeftForeArm')})
rank((68,17.02),(75.37,17.02),-90,8,{1:(4,-31),4:(0,0,'RightArm')})
rank((73.33,10.98),(73.33,13.98),0,4)
rank((75.37,13.02),(75.37,16.02),180,4,{1:(-34,18),3:(-8,28)})
rank((73.33,9.98),(81.77,9.98),90,9,{1:(21,37,'LeftArm'),6:(-23,-14)})
rank((75.37,12.02),(79.73,12.02),-90,5,{2:(-9,48)})
rank((79.73,13.08),(79.73,17.36),0,5,{2:(0,0,'LeftForeArm')})
rank((81.77,11.05),(81.77,16.38),180,6,{0:(-37,-24),4:(13,-36)})
rank((79.73,18.42),(95.99,18.42),-90,16,{1:(6,23),7:(-27,19,'RightForeArm'),13:(17,-41)})
rank((82.78,16.38),(94.01,16.38),90,12,{2:(-22,-11),6:(30,-16),10:(0,0,'LeftArm')})
rank((94.01,14.98),(104.43,14.98),90,11,{4:(-4,-35),9:(28,21)})
rank((95.99,17.02),(106.47,17.02),-90,11,{2:(13,8,'RightArm'),8:(-31,27)})
rank((104.43,7.56),(104.43,13.92),0,7,{1:(4,24),5:(-17,15,'LeftForeArm')})
rank((106.47,8.46),(106.47,15.95),180,8,{2:(29,-32),6:(-14,4)})

# The live unit occupies the end slot of this bank, one place beyond its
# neighbour. Same floor plate, no duplicate inactive body or static blocker.
rank((90.4,5.45),(90.4,15.32),0,10,{2:(-17,7),7:(8,-12,'RightArm')})
rank((91.48,7.56),(103.35,7.56),-90,12,{1:(15,26),7:(-26,15,'LeftArm')})
dock(90.4,4.35,0)
path(0,[(90.4,4.35,0),(99.1,5.05,0),(106,3,0),(116,3,0),(121.5,3,0),(128,3,3),(134.5,3,6),(136,3,6)])

# Close the shallow offset between rows with real steel stops. Occupied
# spaces behind the ranks should not look like alternate pedestrian routes.
for x,y in ((94.01,15.68),(95.99,17.72)):
    box((x,y,.58),(.17,.17,1.16),iron)
    for z in (.86,1.04):box((x,y,z),(.18,.18,.08),dp_hazard,False)
for x,y in ((67,14.8),(67,17.2),(107.43,17.02),(107.43,8.46)):
    mesh('Cargo',(x,y,0),scale=(.57,.96,1),solid=True)
for x in (68.5,71,73.5,80.8,83.3,90.4,92.9,95.4,97.9,100.4,102.9,105.4):
    for y in (-1.25,22.64,24.09):
        mesh('Cargo',(x,y,0),solid=True)
        if y!=22.64:mesh('Cargo',(x,y,1.16),solid=True)
for x,lo,hi in ((77.55,-4,9.44),(77.55,12.56,28),(87.44,-4,15.84),(87.44,18.96,28)):
    length=hi-lo
    n=ceil(length/2.5)
    for k in range(n):
        y=lo+(k+.5)*length/n
        for z in (.15,1.42):
            mesh('Cargo',(x,y,z),90,((length/n-.17)/1.6,1.72,1))
            box((x,y,z-.09),(1.96,length/n,.16),iron,False)
        for side in (-.97,.97):
            box((x+side,y-length/(2*n),1.53),(.09,.09,3.06),'M_Steel',False)
            box((x+side,y,2.8),(.09,length/n,.14),'M_Steel',False)
    block((x,(lo+hi)*.5,1.4),(2,length,2.8))
    for side in (-.97,.97):box((x+side,hi,1.53),(.09,.09,3.06),'M_Steel',False)
    end=hi if lo<0 else lo
    box((x,end,2.53),(1.89,.08,.105),dp_hazard,False)
    point((x,end+(.28 if lo<0 else -.28),2.42),amber,.73,3.2)
for x in (70,74.35,80.75,90.4,95,101,105.45):
    box((x,12,3.56),(.065,27,.09),iron,False)
    for y in (-1,11,25):box((x,y,8.8),(.023,.023,10.4),iron,False)
hold_turns=[(74.35,16),(74.35,11),(80.75,11),(80.75,17.4),(95,17.4),(95,16),(105.45,16)]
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
    (-1.43,-9.20,0,''),(-7.01,-9.20,0,''),(-7.01,-15.65,.035,''),(-1.377,-15.65,.035,''),
    (-1.377,-17.35,.035,'Fuse'),(-1.377,-15.65,.035,''),(-7.01,-15.65,.035,''),(-7.01,-9.20,0,''),
    (-1.43,-9.20,0,''),(-1.43,-2.12,0,'Shutter'),(-2.2,0,0,'Porch'),
    (3,-1,0,''),(1.54,0,0,''),(1.54,3.95,0,''),(1.54,0,0,''),(-4.14,0,0,''),
    (-8.6,2.1,0,'Approach'),(-8.6,3.75,0,'Collect'),(-8.6,5.4,0,'Cast'),
    (-4.09,5.4,0,'Climb'),(-2.39,8.05,4,'Jump'),(-2.4,13.18,4,'Climb'),
    (-.87,14.73,8,'Roof'),(-.87,12,8,''),(2,12,8,''),(36,12,8,'Fall'),
    (36,16,0,''),(47.4,16,0,''),(47.4,17.68,0,''),(50.5,17.68,0,''),
    (50.5,10.15,3.2,''),(50.5,5.45,3.2,'Use'),(52.62,7.36,3.2,'Use'),
    (50.5,8,3.2,''),(50.5,10.15,3.2,''),(50.5,17.68,0,''),
    (52.78,17.68,0,''),(52.78,16,0,''),(60.35,16,0,''),(61.12,14.9,0,'Gate'),(61.12,16,0,''),
    *((x,y,0,'') for x,y in hold_turns),
    (105.44,5.53,0,'Console'),(106,3,0,''),(121.5,3,0,''),(135,3,6,''),
    (148.25,3,6,''),(148.25,10.5,6,''),(162.4,10.5,0,''),
    (164.2,10.5,0,''),(164.2,5.9,0,''),(192.5,5.9,0,''),
    (193.58,6.5,0,''),(205.1,6.5,3.5,''),(205.1,3.2,3.5,'Use'),
    (205.1,6.5,3.5,''),(193.58,6.5,0,''),(192.5,5.9,0,''),
    (166.5,5.9,0,''),(166.5,-17.5,0,'End')]):
    a=mark('Walk%d'%index,(x,y,z))
    if action in ('Approach','Collect','Cast','Roof','Shutter','Fuse','Brace','Cart','Porch'):
        mark('Check'+action,(x,y,z))
    if action:a.set_editor_property('tags',['OpeningAuthor','Kit_Walk%d'%index,'Tap'+action])
