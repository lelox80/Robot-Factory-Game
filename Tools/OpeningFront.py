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
patina = '/Game/Kits/Reclaim/M_Patina'
jamb = '/Game/Kits/Hardware/M_Jamb'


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
# A ripped-out bay sits above the intact ceiling of the staff room.
wall(0, -24, 0, -9.93, 0, 28)
wall(0, -9.93, 0, -5.17, 0, 5.18)
wall(0, -9.93, 0, -5.17, 9.54, 18.46)
wall(0, -5.17, 0, -1.6, 0, 28)
wall(0, -1.6, 0, 1.6, 3.1, 24.9)
wall(0, 1.6, 0, 2.45, 0, 28)
wall(0, 2.45, 0, 4.77, 0, 1.06)
wall(0, 2.45, 0, 4.77, 2.71, 25.29)
wall(0, 4.77, 0, 8, 0, 28)
# Only the bottom of the clerestory has been torn away. Masonry closes
# the old exit at bridge height. The coping forms the last step above it.
wall(0, 8, 0, 10.96, 0, 28)
wall(0, 13.09, 0, 24, 0, 28)
wall(0, 10.96, 0, 13.09, 0, 9.16)
wall(0, 10.96, 0, 13.09, 11.84, 16.16)
for y in (-23, -12, -1.6, 1.6, 8.5, 16.9, 22.9):
    for level in range(5):
        if level == 0 and y in (-1.6, 1.6):
            continue
        mesh('Pier600', (-.41, y, 6*level))
    if abs(y) > 2:
        block((-.4, y, 3), (.8, .83, 6))
    for z in (14, 22):
        mesh('Extractor', (-.16, y-1.16, z), 180)
broken_lights=((-9,1),(-9,2),(-9,6),(-3,0),(-3,1),(-3,2),
               (-3,6),(3,2),(3,5),(3,6),(9,2),(15,0))
for y in range(-21, 23, 6):
    for z in (18, 24):
        mesh('UtilityRun', (-.9, y, z), 180)
    for z in (11.8, 20.2):
        if z==11.8 and y in (9,15):
            lo,hi=(6.16,10.96) if y==9 else (13.09,17.84)
            small((-.18,(lo+hi)/2,z),(.22,hi-lo,1.96),iron)
            edge=(10.96,11.84) if y==9 else (12.16,13.09)
            small((-.18,sum(edge)/2,12.31),(.22,edge[1]-edge[0],.94),iron)
        else:
            small((-.18, y, z), (.22, 5.68, 1.96), iron)
        for k in range(8):
            if z==11.8 and (y,k)==(9,7):
                continue
            if z == 11.8 and (y,k) in broken_lights:
                # The broken pane is fitted in the recess in OpeningReclaim.
                continue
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
    box((0, y, 1.55), (.46, .2, 3.1),jamb)
    small((-.265, y, 1.55), (.073, .16, 3.1), iron)
    for z in (.24, .77, 1.32, 1.87, 2.42, 2.97):
        small((-.305, y, z), (.028, .042, .042), pale)
box((0, 0, 3.26), (.64, 3.63, .32),jamb)
box((0, 0, 1.55), (.19, 3.15, 3.1), '/Game/Kits/Hardware/M_Leaf', True, key='Personnel')
mesh('Trolley', (-1.10, 0, .01), 90, (1.65, 1.19, 1.1), True, key='Obstruction')
# A heavy bin jams the casters. Behind it a pair of bins has been cinched
# onto the cart and braced with strips torn from a shutter. All six parts
# ride with the cart. Only the free-standing bin moves on the first pull.
mesh('Cargo', (-2.04,.18,.01), 86, (1.14375,.76,1.069), True, key='Brace')
mark('BraceEnd',(-2.04,3.04,.01),86)
mesh('Cargo', (-1.112,.417,1.022), 94, (.598,.784,.733), True, key='Barricade0')
mesh('Cargo', (-1.109,-.66,1.429), 84, (.576,.707,.626), True, key='Barricade1')
box((-1.547,-.001,1.637),(2.47,.081,.163),pale,False,90,key='Barricade2',pitch=-15)
box((-1.634,-.091,1.623),(2.283,.078,.139),iron,False,90,key='Barricade3',pitch=17)
box((-1.125,-.639,2.185),(.811,.062,.032),iron,False,3,key='Barricade4')
box((-1.674,-.639,1.769),(.049,.062,.844),iron,False,3,key='Barricade5')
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
# The call station terminates at the nearest pull box. Its buried feeder
# only reappears in sections among the service lines in the adjacent wing.
for y in (-2.28,-2.4):
    small((-.31,y,.997),(.11,.085,.133),iron)
tube_run([(-.311,-2.4,1.02),(-.311,-2.4,.745),(-.311,-2.53,.61),
          (-.311,-4.18,.61),(-.311,-4.3,.73),(-.311,-4.3,.85)],.058,iron)
tube_run([(-.32,-2.28,1.02),(-.32,-2.28,.617),(-.32,-2.33,.532),
          (-.32,-2.44,.47),(-.32,-4.16,.47),(-.32,-4.41,.57),(-.32,-4.41,.93)],.055,ochre)
for y in (-2.59,-3.69):
    small((-.296,y,.538),(.149,.061,.259))
    for z in (.419,.65):
        small((-.379,y,z),(.026,.029,.029),pale)
small((-.318,-4.349,1.119),(.2,.452,.586),iron)
small((-.425,-4.349,1.119),(.036,.395,.535),matte)
for z in (.907,1.329):
    for y in (-4.501,-4.196):
        small((-.451,y,z),(.023,.026,.026),iron)
mesh('UtilityRun',(-.25,-7.72,1.95),180,(.62,1.024,.83))
for y in (-4.36,-4.47):
    tube_run([(-.331,y,1.381),(-.331,y,2.36),(-.331,y-.266,2.61),(-.331,-6.5,2.61)],.047,iron)
for y in (-5.85,-8.92):
    mesh('Extractor',(-.256,y,.458),180,(.86,.89,.839))
zone('01 Yard/Switch house - main cutout')
# Folded enclosure. The inner plate sits proud of the wall ribs. Leave a
# gasket recess between the rim and the moving door, with no flush faces.
enamel='/Game/Kits/Entry/M_Switchgear'
box((-.227,-17.35,1.46),(.118,1.02,1.33),iron,False,180,key='EntrancePower')
for y in (-17.86,-16.84):
    small((-.359,y,1.463),(.359,.061,1.247),iron)
    small((-.544,y,1.463),(.009,.039,1.244),binder)
for z in (.808,2.12):
    small((-.359,-17.35,z),(.359,1.081,.066),iron)
    small((-.544,-17.35,z),(.009,1.062,.041),binder)
small((-.375,-17.35,2.192),(.57,1.2,.059),iron,pitch=6)
# Hinge at the left jamb. The door and its hardware turn as one rigid leaf.
mark('CoverHinge',(-.589,-17.863,1.459))
box((-.589,-17.35,1.459),(.074,1.025,1.322),enamel,False,key='FuseCover')
box((-.674,-16.985,1.433),(.103,.061,.295),iron,False,key='CoverGrip')
box((-.631,-17.39,1.677),(.018,.317,.243),ochre,False,key='CoverPlate')
for i,(y,z,a) in enumerate(((-17.403,1.721,38),(-17.391,1.683,90),(-17.378,1.644,38))):
    b=box((-.642,y,z),(.011,.026,.097),iron,False,key='Bolt%d'%i)
    b.set_actor_rotation(R(roll=a),False)
for z in (1.016,1.901):
    tube_run([(-.44,-17.859,z),(-.593,-17.859,z)],.072,iron)
    tube_run([(-.591,-17.859,z-.078),(-.591,-17.859,z+.078)],.081,iron)
    tube_run([(-.444,-17.859,z-.078),(-.444,-17.859,z+.078)],.081,iron)
for y in (-17.734,-16.966):
    for z in (1.022,1.272,1.522,1.772):
        tube_run([(-.281,y,z),(-.303,y,z)],.161,binder)
        tube_run([(-.302,y,z),(-.384,y,z)],.126,paper)
        tube_run([(-.357,y,z),(-.372,y,z)],.146,paper)
        tube_run([(-.382,y,z),(-.41,y,z)],.087,iron)
        tube_run([(-.41,y,z),(-.418,y,z)],.042,binder)
    tube_run([(-.298,y,1.807),(-.298,y,1.917),(-.298,-17.35,1.978)],.032,ochre)
small((-.318,-17.35,1.46),(.073,.522,.794),enamel)
for y in (-17.558,-17.142):
    for z in (1.122,1.792):
        tube_run([(-.354,y,z),(-.364,y,z)],.032,iron)
        small((-.369,y,z),(.006,.021,.005),paper)
for y in (-17.48,-17.22):
    small((-.378,y,1.46),(.051,.063,.583),iron)
    for z in (1.164,1.759):
        small((-.407,y,z),(.108,.076,.045),paper)
box((-.46,-17.35,1.28),(.14,.37,.11),ochre,False,180,key='BreakerHandle')
small((-.295,-17.35,1.002),(.056,.514,.14),iron)
for y in (-17.46,-17.35,-17.24):
    small((-.34,y,1.008),(.066,.065,.044),paper)
point((-1.15,-17.49,1.96),amber,1.34,2.76)

zone('02 Personnel/Abandoned shift')
floor(0,12,-8,5,0)
floor(0,12,-8,5,4.4,'M_Steel')
for y in (-8,5):
    wall(0,y,12,y,0,4.2)
# OpeningBreak fits the locked door, hardware and collision in this opening.
wall(12,-8,12,.421,0,4.2)
wall(12,1.859,12,5,0,4.2)
wall(12,.421,12,1.859,2.45,1.75)
# Beyond the glass a fallen load bears against the jamb. Leave a narrow
# glimpse of the continuation on the left of the top crate.
floor(12,16,-.72,3,0)
floor(12,16,-.72,3,3.59,matte)
for y in (-.72,3):
    wall(12,y,16,y,0,3.39)
wall(16,-.72,16,3,0,3.39)
mesh('Cargo',(12.764,1.055,0),83,(1.13,1.01,1),solid=True)
mesh('Cargo',(12.888,1.568,1.16),99,(.813,.85,.835),solid=True)
mesh('Trolley',(14.138,.334,0),68,solid=True)
mesh('RibPanel',(15.879,1.14,0),180,(1,1,.837))
small((12.227,1.102,1.093),(2.231,.123,.149),binder,90,pitch=32)
point((12.264,.809,2.282),amber,2.04,2.135)
point((14.905,.56,2.26),cold,.66,3.05)
point((10.684,1.075,2.847),mint,1.192,3.93)
wall(5,-8,5,-3,0,4.2)
for y in (-6,-5.07,-4.14,-3.21):
    locker(11.25,y,0,180)
for y in (-6.22,-5.29,-4.36):
    locker(.7,y,0,0)
mesh('UtilityRun',(6,-7.89,2.7),90)
mesh('UtilityRun',(3.17,4.86,2.77),-90)
mesh('Extractor',(11.86,-1.7,2.35),180,(1,1,.93))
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
    box((6.3,y,1.99),(.152,.091,1.99),jamb)
for z in (2.43,2.94):
    box((6.3,2.5,z),(.134,4.8,.079),jamb)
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
bench(11.21,3.405,2.38)
for y in (2.53,3.086,3.643,4.2):
    small((11.78,y,1.77),(.242,.056,.055))
    small((11.674,y,1.831),(.058,.058,.154),iron)
small((11.814,3.405,1.76),(.122,2.38,.233),pale)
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
small((11.804,3.405,2.676),(.117,2.38,1.273),iron)
small((11.726,3.405,2.676),(.061,2.278,1.146),binder)
for i in range(5):
    yy=2.553+.426*i
    zz=2.69+.173*sin(i*8)
    if i==4:continue
    small((11.683,yy,zz),(.015,.312,.447),paper)
    for j in range(5):
        small((11.67,yy,zz+.121-.048*j),(.008,.225 if j else .16,.016 if j else .032),iron)
    small((11.65,yy,zz+.205),(.024,.022,.02),ochre)
for i in range(2):
    small((11.677,4.268,2.817-i*.366),(.009,.141,.032),paper)
point((10.15,3.34,2.89),amber,.64,4)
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
    box((0,y,1.885),(.246,.066,1.65),jamb)
for z in (1.076,2.38,2.692):
    box((0,3.61,z),(.234,2.29,.062),jamb)
block((0,3.61,1.885),(.086,2.29,1.65))
box((.171,3.61,.948),(.572,2.58,.116))
mark('BoothWindow',(.49,3.95,1.10))
small((.17,2.78,1.082),(.27,.44,.03),iron)
prop('EnamelCup',(.21,2.76,1.158),-82)
point((.89,3.83,1.78),amber,.79,2.7)

zone('03 Facade/Fire escape')
# A fixed guide bolts into the platform. The nested lower section drops on impact.
mesh(service+'Guide',(-3.19,5.4,1.94),material=patina)
mesh(service+'Ladder',(-3.34,5.4,2.11),key='SlideRail',material=patina)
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
# The fixed flight rises between two intakes to the actual air plant roof.
mesh(service+'Guide',(-2.60,16.76,6.45),90,(1,1,1.22),material=patina)
mesh(service+'Ladder',(-2.60,16.61,4.04),90,(1,1,1.16),material=patina)
block((-2.60,16.68,6.56),(.91,.14,5.12))
mark('Climb1',(-2.60,16.01,4),90)
mark('Top1',(-2.60,17.74,9.16),90)
for x in (-3.09,-2.11):
    for z in (4.11,6.31,8.52):
        small((x,16.78,z),(.13,.52,.103),iron)
    tube_run([(x,16.73,8.94),(x,16.73,9.68),(x,16.89,9.84),
              (x,17.11,9.84),(x,17.25,9.70),(x,17.25,9.16)],.062,patina)
    small((x,17.25,9.178),(.17,.18,.036),iron)
point((-4.08,5.28,3.08),cold,.32,3.13)
point((-2.54,15.77,6.32),cold,.98,4.4)

zone('01 Yard/Spalled concrete')
# Crumbled wheel stops beside the lane, with loose chunks for repeat attempts.
for i,(x,y) in enumerate(((-7.48,3.75),(-5.84,7.57),(-12.29,3.86))):
    mesh(service+'Footing',(x,y,0),i*90)
    block((x,y,.26),(.75,.78,.52))
    mesh(service+'LooseStone',(x,y,.594),-28+i*76,(1.34,1.34,1.25),key='Stone%d'%i)
mesh(service+'LooseStone',(-5.25,2.21,.096),63,(1.33,1.41,1.11),key='Stone3')
point((-7.55,3.34,1.21),amber,.96,3.31)
zone('03 Facade/Fire escape')
for lo,hi in ((4.3,8),(9.72,16.92)):
    floor(-3.16,-.1,lo,hi,4,matte)
    rail(-3.12,max(6.42,lo),-3.12,min(14.55,hi),4)
    for y in (lo+.19,hi-.19):
        box((-1.68,y,3.65),(3,.16,.3))
        box((-1.58,y,2.78),(3.36,.1,.16),pitch=-34)
    for x in (-2.84,-.43):
        small((x,(lo+hi)/2,3.76),(.16,hi-lo,.146))
# Low tread back onto the stair from the adjacent fan-house roof.
box((-3.42,15.28,3.763),(.51,1.39,.166),matte)
# The hanging bay came down unevenly. Bent metal remains below the tread
# plane and off the capsule channel. Leave 1.72 m between solid treads.
for i,(x,length,angle) in enumerate(((-2.951,.65,68),(-2.624,.93,82),
        (-2.299,1.159,76),(-1.973,.762,66),(-1.642,.481,54),
        (-1.316,.337,36),(-.987,.171,44),(-.664,.862,77),(-.342,.741,65))):
    half=length*.5
    dy=half*cos(radians(angle))
    dz=half*sin(radians(angle))
    small((x,7.983+dy,3.926-dz),(length,.31,.095),matte,90,-angle)
    small((x,7.975+dy,3.959-dz),(length,.032,.066),iron,90,-angle)
    small((x,7.979+2*dy,3.923-2*dz),(.068,.257,.056),pale,90,-angle)

# At eye level the torn wearing plate must interrupt the straight edge.
# Project each lip from its fasteners; keep the centre of the landing clear.
def torn_plate(root, yaw, tilt, length, width, finish=matte):
    rise=sin(radians(tilt))
    run=cos(radians(tilt))
    def along(s):
        return (root[0]+s*run*cos(radians(yaw)),root[1]+s*run*sin(radians(yaw)),root[2]+s*rise)
    small(along(length*.5),(length,width,.061),finish,yaw,tilt)
    small(along(length-.014),(.032,width+.006,.069),pale,yaw,tilt)
    return along(length)


# The wall end buckled upwards while the unsupported outer lip curled under.
for x,length,width,tilt,yaw in (
        (-.412,.79,.34,31,-81),(-.755,.6,.312,24,-83),(-1.04,.474,.211,8,-86),
        (-1.353,.23,.33,-44,-92),(-1.724,.144,.188,-67,-101),
        (-2.093,.361,.324,-58,-103),(-2.427,.565,.251,-41,-101),
        (-2.769,.792,.339,-32,-98),(-3.022,.615,.108,-26,-93)):
    end=torn_plate((x,9.813,3.966),yaw,tilt,length,width)
    if x>-.9:
        torn_plate(end,yaw+5,-36 if x>-.5 else -18,.226,width*.96)
    elif x<-2.4:
        torn_plate(end,yaw,-78,.38 if x<-2.7 else .166,width*.93,iron)
for x,y,width,length,tilt,yaw in ((-.62,7.85,.49,.502,-21,81),(-1.09,7.922,.24,.209,-32,94),
        (-2.11,7.886,.217,.28,-13,82),(-2.637,7.63,.37,.796,13,112),(-3.009,7.81,.148,.428,31,86)):
    torn_plate((x,y,3.976),yaw,tilt,length,width)
# The top rail was dragged inwards, back on itself, with one baluster still attached.
tube_run([(-3.126,9.791,5.013),(-3.021,9.474,4.997),(-2.829,9.199,4.858),
          (-2.713,9.132,4.619),(-2.676,9.253,4.189),(-2.629,9.111,3.775)],.078,patina)
tube_run([(-3.126,9.791,4.549),(-2.99,9.48,4.505),(-2.671,9.246,4.171),
          (-2.542,9.001,4.034)],.061,patina)
tube_run([(-2.829,9.199,4.858),(-2.891,9.39,4.401)],.048,iron)
tube_run([(-2.546,9.008,4.037),(-2.476,8.891,3.958)],.046,pale)
# Part of a conduit ripped off the wall and pulled its fixings out of the landing.
small((-.344,10.447,4.021),(.19,.132,.052),iron,19)
small((-.352,10.416,4.06),(.115,.05,.077),pale,19)
tube_run([(-.344,10.447,3.988),(-.344,10.447,4.066),(-.517,9.951,4.052),(-.718,9.66,4.2),
          (-.929,9.329,4.273),(-1.155,9.151,4.028),(-1.268,9.197,3.288)],.064,iron)
tube_run([(-1.267,9.196,3.321),(-1.344,9.174,3.044),(-1.497,9.26,2.966)],.026,ochre)
for x,y,a in ((-2.441,10.14,8),(-1.085,10.018,-26),(-1.13,9.877,36),(-.907,10.41,47)):
    small((x,y,4.008),(.133,.059,.013),iron,a)
    small((x,y,4.024),(.031,.035,.021),pale,a)

for x in (-2.91,-.611):
    tube_run([(x,7.78,3.762),(x,8.343,3.435),(x+.07,8.57,2.184),
              (x+.18,8.118,1.728)],.108,iron)
    tube_run([(x,9.873,3.739),(x-.11,9.511,3.521),(x+.017,9.33,3.083)],.107)
# The outer handrail twisted out with its last post. Keep its silhouette
# outside the running lane even where it bends back towards the parapet.
for z in (4.549,5.013):
    tube_run([(-3.13,7.887,z),(-3.24,8.168,z-.059),(-3.394,8.364,z-.53),
              (-3.504,8.314,z-1.024),(-3.658,8.018,z-1.55)],.054,iron)
tube_run([(-3.72,8.098,3.411),(-3.504,8.314,3.071),(-3.449,7.72,2.817)],.056)
tube_run([(-.353,7.88,4.113),(-.36,8.456,3.828),(-.433,8.948,2.88),
          (-.51,9.224,2.833),(-.46,9.788,3.833)],.039,ochre)
for x,y,a in ((-3.49,8.677,17),(-2.277,8.811,-21),(-3.15,9.13,-38)):
    small((x,y,.081),(.94,.274,.082),matte,a,5)
    small((x+.08,y+.065,.132),(.166,.074,.025),iron,a,7)
# Lacing and sheet metal below the broken bay were ripped out with it.
for x,y,z,a in ((-.398,7.963,6.884,13),(-.289,9.08,6.451,-8),(-.217,9.727,5.874,6)):
    small((x,y,z),(.076,.659,1.714),pale,0,a)
    for off in (-.215,0,.215):
        small((x-.058,y+off,z),(.068,.037,1.676),iron,0,a)
for a,b in (((-.38,7.74,7.92),(-.79,8.37,7.606)),
            ((-.79,8.37,7.606),(-.72,8.862,7.178)),
            ((-.72,8.862,7.178),(-.938,8.789,6.601))):
    tube_run([a,b],.087,iron)
rail(-3.14,4.34,-.38,4.34,4)

# The sheeted return around the corner pier narrows to a bare cornice.
# It ends at the ripped window. No upper gallery crosses the void below.
zone('03 Facade/Air plant coping')
mark('RoofTurn',(-1.32,17.74,9.16),-90)
mark('RoofCorner',(-1.32,15.94,9.16),-90)
mark('Sill',(-.83,15.22,9.16),-90)
mark('Breach',(-.83,12,9.16))
mark('BreachLip',(.10,12,9.16))
floor(-1.86,-.1,15.66,16.90,9.16,matte)
floor(-1.32,-.1,11.22,15.66,9.16,matte)
block((-.44,16.9,10.25),(.86,.90,2.18))
for x,a,b in ((-1.86,15.66,16.90),(-1.32,11.22,15.66)):
    small((x,(a+b)/2,9.074),(.064,b-a,.204),patina)
    small((x+.073,(a+b)/2,9.164),(.121,b-a,.011),iron)
    for y in (a+.094,b-.174):
        for dx in (.06,.116):
            small((x+dx,y,9.177),(.024,.024,.021),patina)
for y in (11.375,13.32,15.414,16.51):
    reach=1.69 if y>15.66 else 1.18
    small((-.1-reach/2,y,8.885),(reach,.119,.162),iron)
    tube_run([(-.121,y,8.087),(-reach,y,8.876)],.095,patina)
    small((-.14,y,8.257),(.11,.193,.883),patina)
for y in (11.91,13.36,14.27,15.65,16.59):
    small((-.711,y,9.165),(1.16,.038,.012),patina)
for y in (13.58,15.71):
    small((-.134,y,9.31),(.08,.825,.32),patina)
# A strip of flashing curls off the last bracket into the rain.
for x,length,angle in ((-1.17,.71,-68),(-.84,.32,-34),(-.49,.47,-51),(-.23,.186,-27)):
    torn_plate((x,11.268,9.115),-90,angle,length,.176 if x>-.3 else .316,patina)
for y,tilt,length in ((10.987,45,.335),(11.237,66,.234),(11.54,76,.28),
                      (11.818,42,.108),(12.085,35,.204),(12.87,74,.586)):
    torn_plate((-.122,y,11.877),180,-tilt,length,.244,iron)
# A mullion has been pulled out of the left reveal, the glazing on the
# right still hangs from its head rail. Keep the middle of the sill bare.
tube_run([(-.345,10.966,12.61),(-.345,10.966,10.607),(-.507,11.03,10.151),
          (-.426,11.171,9.678),(-.22,11.08,9.344)],.068,patina)
tube_run([(-.338,10.61,10.836),(-.379,10.995,10.733),(-.56,11.232,10.151)],.053,iron)
for y,z,w,h,ang in ((11.065,9.45,.31,.61,7),(11.028,9.992,.204,.48,-25),
                    (12.998,9.316,.28,.349,12),(12.957,11.441,.278,.879,6)):
    small((-.031,y,z),(.23,w,h),pale,0,ang)
for x,y,a in ((-.413,11.481,-23),(-.628,11.4,22),(-.276,12.59,39),(-.493,12.85,65)):
    small((x,y,9.184),(.174,.089,.058),pale,a,7)
    small((x-.097,y+.073,9.173),(.063,.074,.028),iron,a-18)

# The first rail bay inside is missing in OpeningYard. Its left stringer
# and tread edge have folded down. The buckled top tube is still tied to
# both uprights, keeping the undercroft inaccessible from the landing.
zone('03 Facade/Sheared bridge edge')
for x,length,tilt in ((.226,1.067,-72),(.541,.736,-63),(.86,.541,-44),
                      (1.174,.687,-58),(1.491,.404,-35),(1.804,.231,-27)):
    torn_plate((x,11.04,7.935),-90,tilt,length,.31,matte)
tube_run([(.124,10.945,6.83),(.546,10.642,6.95),(1.486,10.69,7.397),
          (2.064,10.967,7.848)],.155,iron)
tube_run([(.114,10.97,9.08),(.613,10.976,8.984),(1.032,10.854,8.906),
          (1.453,10.998,9.028),(2.024,10.96,9.043)],.076,patina)
tube_run([(.142,10.97,8.556),(.376,10.96,8.382),(.418,10.775,7.924),
          (.649,10.612,7.507),(.587,10.653,6.969)],.056,patina)
tube_run([(2.016,10.961,8.544),(1.383,10.955,8.373),(1.162,10.815,8.002),
          (1.216,10.763,7.508)],.061,patina)
for x in (.141,1.987):
    small((x,10.96,8.513),(.085,.096,1.096),iron)
block((1.05,10.96,8.49),(1.9,.095,.98))
zone('03 Facade/Fire escape')
mesh('RibPanel',(-.117,12.11,.02),180)
mesh('UtilityRun',(-.146,12.26,4.82),180)
for y in (10.13,16.55):
    tube_run([(-.642,y,.04),(-.642,y,4.62),(-.702,y,6.12),(-.75,y,7.48)],.157)
small((-2.041,10,11.419),(3.95,.148,.166))
lamp((-3.12,10,11.1),cold,3.56,13,31,-39,-64,True)
point((-1,12,9.75),amber,1.69,6)
zone('01 Yard/Storm')
# Open sky above the wet roof, independent of the switch-house circuit.
point((-3.19,14.55,11.53),(.38,.51,.64),.59,8.6)
stage(2,(1,12,8),0)

# Interior and exterior dressing share the surface and trim helpers above.
for module in ('Break','Annex','Reclaim'):
    file=root/'Tools'/('Opening'+module+'.py')
    exec(compile(file.read_text(encoding='utf-8-sig'),str(file),'exec'),globals().copy())
