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
def sentry(x,y,face):
    for joint in joints:
        mesh('/Game/Breach/SM_A_'+joint,(x,y,.095),face-90)
    block((x,y,.94),(.58,.68,1.86))
    box((x,y,.04),(1.05,1.02,.08),'M_Steel',False)
for col,x in enumerate([70,72.3,76.4,78.7,82.8,85.1,90.4,92.7,96.8,99.1,103.2]):
    for row,y in enumerate([-.75,.66,5.4,6.81,8.22,9.63,12.36,13.77,18.16,19.57,20.98,22.39,23.8,25.21]):
        if (row,col) in [(7,4),(12,3),(5,9),(3,9),(2,9),(9,2),(2,10)]:continue
        if col in (2,3) and 14.<y<21.4:continue
        if col in (6,7) and 8.0<y<16.5:continue
        sentry(x,y,0 if col%2 else 180)
    for y in [1.5,10.4,14.6,25.95]:
        box((x,y,.012),(1.2,.042,.016),iron,False)
    box((x,12,3.56),(.065,27,.09),iron,False)
    for y in [-1,11,25]:box((x,y,8.8),(.023,.023,10.4),iron,False)
# Two long shipping racks interrupt the column. Each has a real cross-aisle at its end.
# They rest on opposite sides of the travelled line and leave the southern run clear.
for x,lo,hi in ((77.55,14.18,20.72),(91.55,7.77,16.50)):
    length=hi-lo
    n=ceil(length/2.5)
    for k in range(n):
        y=lo+(k+.5)*length/n
        for z in (.15,1.42):
            mesh('Cargo',(x,y,z),90,(.93,.89,1))
            box((x,y,z-.09),(1.96,length/n,.16),iron,False)
        for side in (-.97,.97):
            box((x+side,y-length/(2*n),1.53),(.09,.09,3.06),'M_Steel',False)
            box((x+side,y,2.8),(.09,length/n,.14),'M_Steel',False)
    block((x,(lo+hi)*.5,1.4),(2,length,2.8))
    for side in (-.97,.97):box((x+side,hi,1.53),(.09,.09,3.06),'M_Steel',False)
    point((x,lo-.54 if x<80 else hi+.53,2.45),amber,.91,4.4)
hold_turns=[(74.35,16),(74.35,11),(80.75,11),(80.75,17.06),(95,17.06),(95,16),(106,16)]
for i,(x,y) in enumerate(hold_turns):
    mark('Aisle%d'%i,(x,y,0))
# One active unit. The open cross aisle at y=3 aligns with the escape stair.
path(0,[(90.4,3,0),(99.1,3,0),(106,3,0),(116,3,0),(121.5,3,0),(128,3,3),(134.5,3,6),(136,3,6)])
for x in (73,87,101):
    for y in (3,16):
        dust((x,y,2.8),(10,7,5.3))
    hang(x,15.9,8.2,13.6,cold,5.6,radius=16,angle=31,shadow=x==73)
    point((x,16,3.4),mint,1.1,10)
for x in [78,94]:
    hang(x,3,6.6,13.6,cold,3.5,radius=12,angle=33)
    hang(x,24,7.8,13.6,mint,3,radius=15,angle=37)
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
    (36,16,0,''),(50.5,16,0,''),(50.5,5.45,0,'Use'),(52.62,7.36,0,'Use'),
    (50.5,8,0,''),(50.5,16,0,''),(60.35,16,0,''),(61.12,14.9,0,'Gate'),(61.12,16,0,''),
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
