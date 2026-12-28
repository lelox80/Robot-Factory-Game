"""Old packing, hold inspection, dormant Type A inventory and transfer throat."""
zone('04 Dispatch/Arrival belt')
floor(26,54,0,24,0)
floor(26,54,0,24,14,'M_Steel')
split(26,0,24,14,12,4.8,5,8.8)
for y in [0,24]:
    wall(26,y,54,y,0,14)
for x in [27,38,50]:
    for y in [6,18]:mesh('Truss1200',(x,y,12.15),90)
    for y in [.6,23.4]:
        for z in [0,6]:mesh('Pier600',(x,y,z),solid=True)
for x in [29,35,41,47]:
    mesh('UtilityRun',(x,23.89,6),-90)
    mesh('Extractor',(x,.11,4),90)
for x in [30,33,36,39,42,45]:
    mesh(service+'Roller300',(x,12,0))
    block((x,12,.676),(3,1.56,1.352))
    if x in (30,45):mesh(press+'Blank',(x,12,1.36))
# Maintenance steps descend from the middle roller. Keep either end open
# for a direct drop, including the independent clearance probe.
for i in range(8):
    yy=12.92+i*.26
    top=1.36-(i+1)*1.36/9
    box((35.8,yy,top-.10),(1.36,.27,.20))
    box((35.8,yy+.1,top+.002),(1.36,.034,.004),iron,False)
for xx in [35.13,36.47]:
    box((xx,13.89,.51),(2.48,.085,.16),yaw=90,pitch=-31)
for y in [12.93,14.61]:
    box((35.08,y,(1.35 if y<13 else .88)),(.075,.075,1.5))
box((35.08,13.74,1.79),(2,.082,.08),yaw=90,pitch=-17)
point((35.6,14.38,1.98),amber,.67,3.8)
for y in [3.4,20.75]:
    for x in [29,32,35,38,41,44]:
        mesh(press+'TrackBase300',(x,y,0))
        block((x,y,.75),(3,2.1,1.5))
        mesh('Cargo',(x,y,1.53),rng.uniform(-4,4))
    for x in [30.5,36.5,42.5]:mesh(press+'Gantry200',(x,y,0))
for x,y in [(31,8),(33,8),(31,17),(45,7),(48,7),(41,18)]:
    mesh('Trolley',(x,y,0),rng.uniform(-20,20),solid=True)
for x in [30,41]:hang(x,16,6.1,12.2,mint,3.8,shadow=x==41)
hang(36,9,6.3,12.2,cold,3.7,yaw=90,pitch=-57)
point((33,11,3.6),cold,.54,13)
point((48,14,3.1),amber,.79,10)
for x in [31,39,47]:dust((x,13,2.4),(8,9,4.4))
stage(3,(37,12,1.36),12)
supply(46.25,14.23)
mark('Landing',(37,12,1.36))

zone('04 Dispatch/Shift office')
# One broken-off office corner with a counter open to the belt.
for y in [1,11]:wall(43,y,54,y,0 if y==1 else 2.75,4.4 if y==1 else 1.65)
wall(43,1,43,11,0,4.4)
floor(43,54,1,11,4.64,'M_Steel')
for x in [44,46,48]:
    box((x,11,.59),(2,.18,1.18))
    box((x,11,1.95),(.07,.08,1.55))
wall(52,11,54,11,0,2.75)
sign('SHIFT OFFICE',(46,11.17,3.4),90,.38,white)
plaque('Dispatch',(53.76,16,5.6),180,5.6)
for x in [45,46,47,48,49]:
    mesh('/Game/Kits/Field/ToolCabinet',(x,4.4,0),90,solid=True)
for x in [46,47,48]:
    box((x,4.4,1.13),(.67,.46,.58))
    box((x,4.646,1.13),(.49,.04,.36),iron,False)
prop('Flask',(45,4.41,.88))
prop('EnamelCup',(49,4.19,.86))
mesh('/Game/Kits/Field/ToolCabinet',(49.78,4.4,0),90,solid=True)
mesh('/Game/Kits/ShiftDesk/DeskPhone',(49.78,4.48,.76),90)
mark('Phone',(49.78,4.48,1))
point((49.79,4.91,1.66),amber,.84,2.4)
for y in [2.4,8.62]:
    mesh('RibPanel',(43.15,y,0),scale=(1,.72,1))
mesh('Extractor',(43.25,6.1,2.34))
for x in [46,47,48]:
    for z in [1.01,1.13,1.25]:
        box((x+.305,4.64,z),(.042,.05,.047),tube if x==46 else 'M_Steel',False)
mesh('Breaker',(53.85,7.36,.74),180,key='BypassSwitch')
plaque('Note',(53.81,6.16,1.54),180,1.36)
sign('CONVEYOR  /  BYPASS',(53.79,7.39,2.36),180,.21,mint)
lamp((52,6,3.67),amber,4.7,6,52,15,-52,True)
point((49,4,1.7),mint,.78,4.5)
point((50.5,10,2.4),amber,1.4,5)
locker(44,8.45,0,0)
locker(44,9.37,0,0)
split(54,0,24,14,16,3.52)
box((54,16,1.78),(.18,3.48,3.56),'M_Steel',True,key='Bypass')
sign('04    /    GOODS IN',(53.77,16,3.87),180,.29,mint)
point((52,16,3.32),mint,1.86,6)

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
split(66,-4,28,16,16,3.3)
sign('UNIT STORAGE',(65.72,16,4.05),180,.37,cold)
stage(4,(65,16,0),-7)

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
        if (row,col) in [(7,4),(12,3),(5,9),(3,9),(2,9),(9,2)]:continue
        sentry(x,y,0 if col%2 else 180)
    for y in [1.5,10.4,14.6,25.95]:
        box((x,y,.012),(1.2,.042,.016),iron,False)
    box((x,12,3.56),(.065,27,.09),iron,False)
    for y in [-1,11,25]:box((x,y,8.8),(.023,.023,10.4),iron,False)
# One active unit. The open cross aisle at y=3 aligns with the escape stair.
path(0,[(99.1,6.81,0),(99.1,3,0),(106,3,0),(116,3,0),(121.5,3,0),(128,3,3),(134.5,3,6),(136,3,6)])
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
stage(5,(104.2,3.9,0),17)
mesh('Trolley',(108,3,0),90,(1.65,1,1.16),True,'Carrier')
# A narrow lift frame prevents vaulting over the locked carrier.
box((108,3,2.52),(.36,3.4,1.66),'M_Steel',True,key='CarrierFrame')
mesh('Breaker',(107.85,5.99,.64),180,key='Release')
plaque('Transfer',(107.63,3,5.17),180,4.8)
plaque('Release',(107.68,5.99,2.72),180,2.24)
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
    (-2.52,0,0,'Cart'),(-3,-2.12,0,''),(-1.43,-2.12,0,'Check'),
    (-1.81,-10.04,0,'Fuse'),(-1.43,-2.12,0,'Shutter'),(-2.2,0,0,''),
    (3,-1,0,''),(1.54,0,0,''),(1.54,3.95,0,''),(1.54,0,0,''),(-4.14,0,0,''),
    (-8.6,2.1,0,''),(-8.6,3.75,0,'Collect'),(-8.6,5.4,0,'Cast'),
    (-4.09,5.4,0,'Climb'),(-2.39,8.05,4,'Jump'),(-2.4,13.18,4,'Climb'),
    (-.87,14.73,8,''),(-.87,12,8,''),(2,12,8,''),(36,12,8,'Fall'),
    (36,16,0,''),(50.5,16,0,''),(50.5,5.45,0,'Use'),(52.62,7.36,0,'Use'),
    (50.5,8,0,''),(50.5,16,0,''),(64.8,16,0,''),(106,16,0,''),
    (106.34,6,0,'Use'),(106,3,0,''),(121.5,3,0,''),(135,3,6,''),
    (148.25,3,6,''),(148.25,10.5,6,''),(162.4,10.5,0,''),
    (164.2,10.5,0,''),(164.2,5.9,0,''),(192.5,5.9,0,''),
    (193.58,6.5,0,''),(205.1,6.5,3.5,''),(205.1,3.2,3.5,'Use'),
    (205.1,6.5,3.5,''),(193.58,6.5,0,''),(192.5,5.9,0,''),
    (166.5,5.9,0,''),(166.5,-17.5,0,'End')]):
    a=mark('Walk%d'%index,(x,y,z))
    if action:a.set_editor_property('tags',['OpeningAuthor','Kit_Walk%d'%index,'Tap'+action])
