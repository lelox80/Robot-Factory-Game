"""West elevation and night-shift locker room. Distances in metres.
The rise along the east face of the maintenance trunk stays open for climbing.
"""
matte = 'M_Steel'
iron = '/Game/Kits/Entry/M_Trim'
paper = '/Game/Kits/Entry/M_Paper'
binder = '/Game/Kits/Entry/M_Binder'
pale = 'M_Wall'
stop = '/Game/Factory/M_Stop'
field = '/Game/Kits/Field/'
cylinder = '/Engine/BasicShapes/Cylinder'


def tube_run(points, diameter=.044, mat=matte):
    """Cylindrical sections with slight overlap at mitres. No invisible ledges."""
    for a, b in zip(points, points[1:]):
        x, y, z = (j-i for i, j in zip(a, b))
        length = hypot(hypot(x, y), z)
        centre = tuple((i+j)/2 for i, j in zip(a, b))
        mesh(cylinder, centre, degrees(atan2(y, x)), (diameter, diameter, length+.006),
             material=mat, pitch=degrees(atan2(z, hypot(x, y)))-90)


def small(p, dims, mat=matte, yaw=0, pitch=0):
    box(p, dims, mat, False, yaw, pitch=pitch)


zone('01 Yard/Cladding')
# The deep entrance canopy and inspection window sit between two uprights.
# The opening above the sill frames the real outer ladder from inside.
wall(0, -24, 0, -1.6, 0, 28)
wall(0, -1.6, 0, 1.6, 3.1, 24.9)
wall(0, 1.6, 0, 2.45, 0, 28)
wall(0, 2.45, 0, 4.77, 0, 1.06)
wall(0, 2.45, 0, 4.77, 2.71, 25.29)
wall(0, 4.77, 0, 8, 0, 28)
split(0, 8, 24, 28, 12, 3.6, 8, 3.5)
for y in (-23, -12, -1.6, 1.6, 8.5, 16.9, 22.9):
    for level in range(5):
        if level == 0 and y in (-1.6, 1.6):
            continue
        mesh('Pier600', (-.41, y, 6*level))
    if abs(y) > 2:
        block((-.4, y, 3), (.8, .83, 6))
    for z in (14, 22):
        mesh('Extractor', (-.16, y-1.16, z), 180)
for y in range(-21, 23, 6):
    for z in (18, 24):
        mesh('UtilityRun', (-.9, y, z), 180)
    for z in (11.8, 20.2):
        small((-.18, y, z), (.22, 5.68, 1.96), iron)
        for k in range(8):
            small((-.304, y-2.42+.69*k, z), (.04, .61, 1.77),
                  tube if (int(z)+y+k*5) % 17 == 0 else matte)
for y in (-22, -9, -6, -3, 18.9, 21.9):
    mesh('RibPanel', (-.11, y, 0), 180)
for y in (-19, -7, 5, 17):
    mesh('Truss1200', (-.73, y, 15.43), 90)
for y in (-21.4, -11.42, 18.05):
    tube_run([(-.46, y, .06), (-.46, y, 13.82), (-.96, y, 14.42), (-.96, y, 24)], .24)
    for z in (.52, 4.25, 8.18, 12.26):
        small((-.39, y, z), (.53, .32, .09), iron)

zone('01 Yard/Staff portal')
plaque('Gate', (-1, 0, 7.65), 180, 8.6)
for y in (-3.15, 3.15):
    small((-.73, y, 7.52), (.38, .2, 4.5))
    tube_run([(-.81,y,6.51),(-.74,y,5.25),(-2.62,y,3.98)], .082, iron)
box((-1.56, 0, 3.86), (3.16, 6.46, .22))
for y in (-3.19, 3.19):
    small((-1.56, y, 3.94), (3.21, .09, .27), iron)
    mesh(works+'Camera', (-2.48, y, 3.63), 170)
for y in (-2.62, -1.5, -.43, .43, 1.5, 2.62):
    small((-1.59, y, 3.69), (3.07, .08, .13))
small((-3.12, 0, 3.84), (.16, 6.59, .34), iron)
for y in (-1.6, 1.6):
    box((0, y, 1.55), (.46, .2, 3.1))
    small((-.265, y, 1.55), (.073, .16, 3.1), iron)
    for z in (.24, .77, 1.32, 1.87, 2.42, 2.97):
        small((-.305, y, z), (.028, .042, .042), pale)
box((0, 0, 3.26), (.64, 3.63, .32))
box((0, 0, 1.55), (.19, 3.15, 3.1), matte, True, key='Personnel')
mesh('Trolley', (-1.10, 0, .01), 90, (1.65, 1.19, 1.1), True, key='Obstruction')
mark('Outside', (-.58, 0, 0), 180)
# The caster scuffs precede the player and continue into the clear pocket.
for x in (-1.46, -.74):
    for y, length in ((-.9,.43), (-.18,.79), (.87,.64), (2.12,1.31), (3.18,.53)):
        small((x, y, .023), (.032, length, .004), matte)
lamp((-1.53, .02, 3.51), amber, 4.3, 8, 52, 180, -72, True)
point((-4.03, .12, 5.35), amber, 1.32, 9.5)
lamp((-1.13, 0, 11.35), cold, 2.2, 8, 62, 0, -73)

zone('01 Yard/Power loop')
ochre = '/Game/Kits/Entry/M_Cable'
# Recessed call button, independent display and line of conduit clips.
# The scenario puts the changing text 15 mm in front of this glass.
box((-.28,-2.12,1.55),(.22,.72,.31),'/Game/Kits/Entry/M_Display',False,180,key='DoorPanel')
point((-.82,-2.12,1.62),(.86,.95,1.),2.9,.97)
small((-.297,-2.12,1.4),(.16,.83,.77))
small((-.405,-2.12,1.74),(.2,.82,.039),iron)
for y in (-2.5,-1.74):
    small((-.39,y,1.55),(.03,.033,.36),pale)
for z in (1.38,1.72):
    small((-.39,-2.12,z),(.03,.75,.03),pale)
tube_run([(-.38,-2.12,1.221),(-.444,-2.12,1.221)],.174,iron)
tube_run([(-.45,-2.12,1.221),(-.465,-2.12,1.221)],.117,ochre)
for y in (-2.414,-1.826):
    for z in (1.142,1.19,1.238,1.286):
        small((-.391,y,z),(.03,.091,.012),iron)
# The outer run dips where two saddles have come loose. The second line
# disappears into the masonry through its own compression gland.
for y in (-2.28,-2.4,-9.86,-10.07):
    small((-.31,y,.997 if y > -6 else .76),(.11,.085,.133),iron)
tube_run([(-.311,-2.4,1.02),(-.311,-2.4,.745),(-.311,-2.53,.61),
          (-.311,-9.7,.61),(-.311,-9.86,.75),(-.311,-9.86,.85)],.058,iron)
tube_run([(-.32,-2.28,1.02),(-.32,-2.28,.617),(-.32,-2.33,.532),
          (-.32,-2.44,.47),(-.32,-4.76,.47),(-.42,-5.7,.314),
          (-.44,-6.12,.31),(-.32,-7.16,.47),(-.32,-9.85,.47),
          (-.32,-10,.525),(-.32,-10.07,.624),(-.32,-10.07,.87)],.061,ochre)
for y in (-2.59,-3.69,-4.73,-7.21,-8.34,-9.53):
    small((-.296,y,.538),(.149,.061,.259))
    for z in (.419,.65):
        small((-.379,y,z),(.026,.029,.029),pale)
for y in (-3.57,-6.04,-8.33):
    point((-.98,y,1.15),amber,.65,2.88)
# Folded enclosure. The inner plate sits proud of the wall ribs. Leave a
# gasket recess between the rim and the moving door, with no flush faces.
enamel='/Game/Kits/Entry/M_Switchgear'
box((-.227,-10.04,1.46),(.118,1.02,1.33),iron,False,180,key='EntrancePower')
for y in (-10.55,-9.53):
    small((-.359,y,1.463),(.359,.061,1.247),iron)
    small((-.544,y,1.463),(.009,.039,1.244),binder)
for z in (.808,2.12):
    small((-.359,-10.04,z),(.359,1.081,.066),iron)
    small((-.544,-10.04,z),(.009,1.062,.041),binder)
small((-.375,-10.04,2.192),(.57,1.2,.059),iron,pitch=6)
# Hinge at the left jamb. The door and its hardware turn as one rigid leaf.
mark('CoverHinge',(-.589,-10.553,1.459))
box((-.589,-10.04,1.459),(.074,1.025,1.322),enamel,False,key='FuseCover')
box((-.674,-9.675,1.433),(.103,.061,.295),iron,False,key='CoverGrip')
box((-.631,-10.08,1.677),(.018,.317,.243),ochre,False,key='CoverPlate')
for i,(y,z,a) in enumerate(((-10.093,1.721,38),(-10.081,1.683,90),(-10.068,1.644,38))):
    b=box((-.642,y,z),(.011,.026,.097),iron,False,key='Bolt%d'%i)
    b.set_actor_rotation(R(roll=a),False)
for z in (1.016,1.901):
    tube_run([(-.44,-10.549,z),(-.593,-10.549,z)],.072,iron)
    tube_run([(-.591,-10.549,z-.078),(-.591,-10.549,z+.078)],.081,iron)
    tube_run([(-.444,-10.549,z-.078),(-.444,-10.549,z+.078)],.081,iron)
for y in (-10.424,-9.656):
    for z in (1.022,1.272,1.522,1.772):
        tube_run([(-.281,y,z),(-.303,y,z)],.161,binder)
        tube_run([(-.302,y,z),(-.384,y,z)],.126,paper)
        tube_run([(-.357,y,z),(-.372,y,z)],.146,paper)
        tube_run([(-.382,y,z),(-.41,y,z)],.087,iron)
        tube_run([(-.41,y,z),(-.418,y,z)],.042,binder)
    tube_run([(-.298,y,1.807),(-.298,y,1.917),(-.298,-10.04,1.978)],.032,ochre)
small((-.318,-10.04,1.46),(.073,.522,.794),enamel)
for y in (-10.248,-9.832):
    for z in (1.122,1.792):
        tube_run([(-.354,y,z),(-.364,y,z)],.032,iron)
        small((-.369,y,z),(.006,.021,.005),paper)
for y in (-10.17,-9.91):
    small((-.378,y,1.46),(.051,.063,.583),iron)
    for z in (1.164,1.759):
        small((-.407,y,z),(.108,.076,.045),paper)
box((-.46,-10.04,1.28),(.14,.37,.11),ochre,False,180,key='BreakerHandle')
small((-.295,-10.04,1.002),(.056,.514,.14),iron)
for y in (-10.15,-10.04,-9.93):
    small((-.34,y,1.008),(.066,.065,.044),paper)
point((-1.15,-10.18,1.96),amber,2.1,3.54)

zone('02 Personnel/Abandoned shift')
floor(0,12,-8,5,0)
floor(0,12,-8,5,4.4,'M_Steel')
for y in (-8,5):
    wall(0,y,12,y,0,4.2)
wall(12,-8,12,5,0,4.2)
wall(5,-8,5,-3,0,4.2)
for y in (-6,-5.07,-4.14,-3.21):
    locker(11.25,y,0,180)
for y in (-6.22,-5.29,-4.36):
    locker(.7,y,0,0)
mesh('UtilityRun',(6,-7.89,2.7),90)
mesh('UtilityRun',(3.17,4.86,2.77),-90)
mesh('Extractor',(11.86,-1.7,2.35),180)
for y in (-6.6,-4.7):
    mesh(field+'ToolCabinet',(7.1,y,0),180,solid=True)
prop('Flask',(7.1,-6.6,.85))
prop('EnamelCup',(7.1,-4.7,.82))
mark('Roster',(7.1,-5.45,1.1))
plaque('Note',(5.18,-5.4,1.58),0,1.15)
# The attendance rack still holds all but three numbered brass tabs.
small((5.15,-4.01,1.57),(.096,1.07,.87))
for row in range(3):
    for col in range(6):
        y,z=-4.421+col*.16,1.31+row*.226
        small((5.22,y,z+.064),(.071,.032,.029),iron)
        if (row,col) not in ((0,3),(1,3),(2,2)):
            small((5.248,y,z),(.017,.088,.16),ochre if col % 3 == 0 else pale)
# Windowed timekeeper booth. A stool, receiver and scattered paperwork
# are visible from the vestibule through a low opening in the partition.
zone('02 Personnel/Timekeeper')
box((6.3,2.5,.51),(.24,4.8,1.02))
box((6.3,2.5,3.59),(.24,4.8,1.24))
for y in (.16,1.43,3.4,4.83):
    box((6.3,y,1.99),(.152,.091,1.99))
for z in (2.43,2.94):
    box((6.3,2.5,z),(.134,4.8,.079))
block((6.3,2.5,1.98),(.1,4.71,1.9))
box((6.43,2.5,1.04),(.89,4.76,.084))
mesh('/Game/Kits/ShiftDesk/DeskPhone',(6.63,3.45,1.089))
prop('Tin',(6.69,.55,1.154))
for y in (1.52,1.84,2.16):
    small((6.59,y,1.107),(.34,.218,.048),paper,5*y)
for x in (4.98,7.36):
    small((x,4.18,3.938),(.11,1.42,.156))
for y in (-6.81,-2.38,1.91):
    small((6,y,4.065),(11.79,.154,.244),iron)
for x in (3.85,8.48):
    tube_run([(x,-7.81,3.81),(x,4.51,3.81),(x,4.76,3.59),(x,4.76,2.95)],.095)
# Built-in changing benches, bolted feet and vented backs.
def bench(x,y,length):
    for i in (-1,0,1):
        small((x+i*.17,y,.48),(.155,length,.062),pale)
    block((x,y,.246),(.5,length,.49))
    for yy in (y-length/2+.24,y+length/2-.24):
        tube_run([(x-.191,yy,.028),(x-.191,yy,.425),(x+.191,yy,.425),(x+.191,yy,.028)],.056,iron)
        small((x,yy,.032),(.52,.136,.052))
bench(9.34,-4.886,3.53)
bench(2.62,-5.63,2.78)
bench(11.21,2.06,3.54)
for y in (.83,1.63,2.43,3.23):
    small((11.78,y,1.77),(.242,.056,.055))
    small((11.674,y,1.831),(.058,.058,.154),iron)
small((11.814,2.06,1.76),(.122,3.55,.233),pale)
mesh('Trolley',(9.39,3.68,0),-17,solid=True)
prop('Flask',(11.21,2.92,.601))
prop('EnamelCup',(9.34,-6.2,.571))
# A chair spun away from the desk, another on its back in the aisle.
def chair(x,y,z,yaw,fallen=False):
    a=radians(yaw)
    def part(dx,dy,dz,w,d,h,material):
        if fallen:
            dx,dz,w,h=dz,-dx,h,w
        small((x+dx*cos(a)-dy*sin(a),y+dx*sin(a)+dy*cos(a),z+dz),(w,d,h),material,yaw)
    for i in (-1,1):
        for j in (-1,1):
            part(.21*i,.21*j,.24,.038,.038,.46,iron)
        part(.21,.21*i,.68,.039,.039,.48,iron)
    part(0,0,.49,.5,.5,.067,pale)
    part(.21,0,.83,.065,.48,.223,pale)
    if not fallen:
        block((x,y,z+.26),(.5,.5,.52),yaw)
chair(7.74,2.2,0,-33)
for x,y,a in ((7.17,.73,19),(5.73,1.11,14),(4.19,.77,65),
              (3.51,.3,97),(3.36,.73,36),(2.65,.53,52),(1.4,.18,22)):
    small((x,y,.008),(.278,.196,.011),paper,a)
    small((x,y,.016),(.05,.024,.004),binder,a)
    for line in range(3):
        s=.04+.022*line
        small((x+s*cos(radians(a)),y+s*sin(radians(a)),.016),(.005,.135,.002),iron,a)
# Open shift files at the pass-through. The lower shelf holds a few left-behind things.
for i in range(11):
    yy=2.21+i*.078
    hh=.261+.029*sin(i*3.1)
    xx=6.644+.038*sin(i*7)
    small((xx,yy,1.085+hh/2),(.218,.067,hh),binder if i%4==0 else iron)
    small((xx-.111,yy,1.247),(.006,.044,.072),paper)
    small((xx-.115,yy,1.255),(.005,.032,.011),iron)
for x,y,a in ((8.32,-3.19,42),(8.11,-3.36,95),(7.91,-3.57,19),(7.62,-3.59,112),(8.89,-4.7,30)):
    small((x,y,.014),(.195,.29,.012),paper,a)
    for j in range(4):
        s=.02*j
        small((x+s*sin(radians(a)),y-s*cos(radians(a)),.022),(.143,.006,.003),iron,a)
# An open first-shift lunch tin on the bench, its lid hanging down.
small((9.34,-3.63,.589),(.277,.42,.148),binder,9)
small((9.34,-3.63,.667),(.24,.38,.014),iron,9)
small((9.16,-3.67,.53),(.02,.42,.264),binder,9,pitch=-17)
small((9.35,-3.7,.68),(.205,.19,.015),paper,12)
prop('Tin',(9.39,-3.22,.583))
# Faded local noticeboard and the bare hooks above the south bench.
small((11.804,2.1,2.676),(.117,3.55,1.273),iron)
small((11.726,2.1,2.676),(.061,3.396,1.146),binder)
for i in range(8):
    yy=.703+.391*i
    zz=2.69+.173*sin(i*8)
    if i==4:continue
    small((11.683,yy,zz),(.015,.312,.447),paper)
    for j in range(5):
        small((11.67,yy,zz+.121-.048*j),(.008,.225 if j else .16,.016 if j else .032),iron)
    small((11.65,yy,zz+.205),(.024,.022,.02),ochre)
for i in range(2):
    small((11.677,2.26,2.817-i*.366),(.009,.141,.032),paper)
point((10.15,1.71,2.89),amber,.64,4)
# A torn-off interior grille leans away from the door. Wear on the jamb
# and a shifted cart are the only clues to the failed evacuation.
for y in (-1.6,1.6):
    for z in (.48,.64,1.27):
        small((.241,y,z),(.023,.16,.031),pale,pitch=14)
for i in range(6):
    small((.42,-2.006-i*.247,.834),(.043,.047,1.78),iron,pitch=16)
for z in (.3,1.43):
    small((.42-(z-.834)*.285,-2.624,z),(.056,1.425,.067))
mesh('Cargo',(4.31,-7.09,0),90,scale=(.86,.78,.62),solid=True)
lamp((9.6,2.32,3.87),mint,3.24,6,40,0,-49,True)
hang(6.6,-5.2,3.25,4.2,amber,3.8,radius=6)
hang(2.39,-5.29,3.51,4.2,cold,1.56,radius=5.1)
point((3,0,2),cold,1.13,7.5)
point((8.7,-.64,2.58),mint,.68,6.7)
point((10.1,-4.58,2.25),amber,.54,4.7)
dust((6,0,2),(11,9,3.6))
stage(1,(4,-1,0),10)

zone('02 Personnel/Watch window')
# A former hatch frames the escape rail. There is no remote ladder switch.
for y in (2.47,3.16,4.74):
    box((0,y,1.885),(.246,.066,1.65))
for z in (1.076,2.38,2.692):
    box((0,3.61,z),(.234,2.29,.062))
block((0,3.61,1.885),(.086,2.29,1.65))
box((.171,3.61,.948),(.572,2.58,.116))
mark('BoothWindow',(.49,3.95,1.10))
small((.17,2.78,1.082),(.27,.44,.03),iron)
prop('EnamelCup',(.21,2.76,1.158),-82)
point((.89,3.83,1.78),amber,.79,2.7)

zone('03 Facade/Fire escape')
# A fixed guide bolts into the platform. The nested lower section drops on impact.
mesh(service+'Guide',(-3.19,5.4,1.94))
mesh(service+'Ladder',(-3.34,5.4,2.11),key='SlideRail')
# Worn transverse brake and two guide shoes. The drop is triggered by a hit
# anywhere on the movable flight, including the brake.
box((-3.394,5.4,2.41),(.088,.797,.166),matte,False,key='Latch')
box((-3.46,5.4,2.41),(.06,.388,.092),binder,False,key='Brake')
for index,side in enumerate((-1,1)):
    box((-3.45,5.4+side*.338,2.41),(.084,.069,.197),iron,False,key='Shoe%d'%index)
hit=box((-3.35,5.4,3.38),(.14,.91,2.54),key='RailHit')
hit.static_mesh_component.set_visibility(False)
hit.static_mesh_component.set_cast_shadow(False)
hit.set_actor_hidden_in_game(True)
for side in (-1,1):
    y=5.4+side*.49
    for z in (2.33,3.83):
        small((-3.245,y,z),(.32,.107,.116),iron)
    tube_run([(-3.22,y,2.3),(-1.73,y,3.78)],.058)
    small((-3.20,y,3.91),(.32,.156,.176),iron)
mark('Climb0',(-4.09,5.4,0))
mark('Top0',(-2.33,5.4,4))
# Fixed second flight. The bottom section stays bolted to the upper landing.
mesh(service+'Guide',(-2.45,13.97,5.94),90)
mesh(service+'Ladder',(-2.45,13.82,4.04),90)
block((-2.45,13.86,5.31),(.91,.12,2.54))
mark('Climb1',(-2.45,13.15,4),90)
mark('Top1',(-2.45,14.73,8),90)
for x in (-2.94,-1.96):
    for z in (4.11,6.31,7.85):
        small((x,13.91,z),(.13,.38,.103),iron)
point((-4.08,5.28,3.08),cold,.32,3.13)
point((-2.54,12.97,6.32),cold,.98,4.4)

zone('01 Yard/Spalled concrete')
# Crumbled wheel stops beside the lane, with loose chunks for repeat attempts.
for i,(x,y) in enumerate(((-7.48,3.75),(-5.84,7.57),(-12.29,3.86))):
    mesh(service+'Footing',(x,y,0),i*90)
    block((x,y,.26),(.75,.78,.52))
    mesh(service+'LooseStone',(x,y,.594),-28+i*76,(1.34,1.34,1.25),key='Stone%d'%i)
mesh(service+'LooseStone',(-5.25,2.21,.096),63,(1.33,1.41,1.11),key='Stone3')
point((-7.55,3.34,1.21),amber,.96,3.31)
zone('03 Facade/Fire escape')
for lo,hi in ((4.3,8.5),(9.72,16)):
    floor(-3.16,-.1,lo,hi,4,matte)
    rail(-3.12,max(6.42,lo),-3.12,min(14.55,hi),4)
    for y in (lo+.19,hi-.19):
        box((-1.68,y,3.65),(3,.16,.3))
        box((-1.58,y,2.78),(3.36,.1,.16),pitch=-34)
    for x in (-2.84,-.43):
        small((x,(lo+hi)/2,3.76),(.16,hi-lo,.146))
# Low tread back onto the stair from the adjacent fan-house roof.
box((-3.42,15.28,3.763),(.51,1.39,.166),matte)
# Recessed floor-break edges and exposed flanges.
for y in (8.47,9.75):
    small((-1.75,y,3.92),(2.72,.071,.18),iron)
    for x in (-2.96,-2.52,-2.08,-1.64,-1.20,-.76):
        small((x,y,4.007),(.061,.074,.009),pale)
rail(-3.14,4.34,-.38,4.34,4)
floor(-3.91,-.1,13.99,16.4,8,matte)
floor(-1.54,-.1,10.38,13.99,8,matte)
rail(-3.88,14,-3.88,16.4,8)
rail(-3.85,16.35,-.3,16.35,8)
rail(-1.54,10.48,-1.54,13.91,8)
for y in (14.21,16.04):
    small((-1.99,y,7.672),(3.86,.18,.27))
    small((-1.98,y,6.69),(4.05,.14,.196),pitch=-27)
for y in (11.32,14.19):
    small((-.828,y,7.635),(1.524,.139,.256))
mesh('RibPanel',(-.117,12.11,.02),180)
mesh('UtilityRun',(-.146,12.26,4.82),180)
for y in (10.13,16.55):
    tube_run([(-.642,y,.04),(-.642,y,4.62),(-.702,y,6.12),(-.75,y,7.48)],.157)
small((-2.041,10,11.419),(3.95,.148,.166))
lamp((-3.12,10,11.1),cold,3.56,13,31,-39,-64,True)
point((-1,12,9.75),amber,1.69,6)
stage(2,(1,12,8),0)

# Interior and exterior dressing share the surface and trim helpers above.
for module in ('Break','Annex'):
    file=root/'Tools'/('Opening'+module+'.py')
    exec(compile(file.read_text(encoding='utf-8-sig'),str(file),'exec'),globals().copy())
