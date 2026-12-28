"""Dispatch 04. Read in OpeningDispatch's scope to reuse inspection_pair below."""


def inspection_pair(center, yaw, first, second=None):
    """Two original inspection CRTs. Center is the floor below the glass seam.

    Yaw is the cabinet rotation. The screens face local -X. Keys name the
    individual 64 x 50 cm glass actors, with an unbound spare left dark.
    For example, inspection_pair((107, 5.95, 0), 0, 'TransferScreen0',
    'TransferScreen1') puts the screens at Y 5.53 and 6.37, Z 1.45.
    """
    x,y,z=center
    angle=radians(yaw)
    def at(u,v,h):
        return (x+u*cos(angle)-v*sin(angle),y+u*sin(angle)+v*cos(angle),z+h)
    # Inspection's model pivot is offset from the glass by (91, 70, 145) cm.
    mesh('/Game/Line/SM_Terminals',at(-.91,-.70,0),yaw)
    block(at(.27,0,.543),(.96,1.88,1.086),yaw)
    # The upper blocker starts behind the glass to leave the full ray target clear.
    block(at(.387,0,1.425),(.708,1.834,.678),yaw)
    for offset,screen in ((-.42,first),(.42,second)):
        mesh('/Game/Line/SM_Glass',at(0,offset,1.45),yaw,
             key=screen,material='/Game/Kits/Entry/M_Display')


# Keep packing-specific names separate from the calling generator's materials.
dp_trim='/Game/Kits/Entry/M_Trim'
dp_buff='/Game/Kits/Entry/M_Paper'
dp_oxide='/Game/Kits/Entry/M_Binder'
dp_hazard='/Game/Kits/Entry/M_Cable'
dp_glass='/Game/Kits/Entry/M_Display'
dp_steel='M_Steel'


def dp_plate(p,d,m=dp_steel,yaw=0,pitch=0):
    box(p,d,m,False,yaw,pitch=pitch)


def dp_pipe(a,b,diameter,m=dp_steel):
    x,y,z=(j-i for i,j in zip(a,b))
    mesh('/Engine/BasicShapes/Cylinder',tuple((i+j)/2 for i,j in zip(a,b)),
         degrees(atan2(y,x)),(diameter,diameter,hypot(hypot(x,y),z)+.002),
         material=m,pitch=degrees(atan2(z,hypot(x,y)))-90)


def dp_pane(x,y,z,width,height,angle):
    # The existing two-sided translucent entry material has a continuous
    # blue-grey tint that fades near the eye. Use one plane per window run.
    pane=actor(u.StaticMeshActor,'Observation glass',(x,y,z))
    pane.set_actor_rotation(R(yaw=angle-90,roll=90),False)
    pane.set_actor_scale3d(V(width,height,1))
    c=pane.static_mesh_component
    setmesh(c,'/Engine/BasicShapes/Plane','/Game/Kits/Entry/M_Rain',False)
    c.set_cast_shadow(False)


zone('04 Dispatch/Arrival belt')
floor(26,54,0,36,0)
floor(26,54,0,36,14,'M_Steel')
split(26,0,17.94,14,12,4.8,5,8.8)
wall(26,22.69,26,25.13,0,14)
wall(26,30.03,26,36,0,14)
for y in [0,36]:
    wall(26,y,54,y,0,14)
for x in [27,38,50]:
    for y in [6,18,30]:mesh('Truss1200',(x,y,12.15),90)
    for y in [.6,23.4,35.4]:
        for z in [0,6]:mesh('Pier600',(x,y,z),solid=True)
for x in [29,35,41,47]:
    mesh('UtilityRun',(x,35.89,6),-90)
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
# Empty trays arrive along the north wall. On the other side of the
# landing, a second line straps the lids and hands off to the wrapping bay.
zone('04 Dispatch/Cradle and strapping')
for y,stops in [(3.4,(29,32,35,38,41)),(20.75,(29,32,35,38,41,44,47,50))]:
    for x in stops:
        mesh(press+'TrackBase300',(x,y,0))
        block((x,y,.758),(3,2.19,1.516))
        if x==29 and y<5:
            mesh(press+'Drawn',(x,y,1.54))
            continue
        mesh('Cargo',(x,y,1.53),rng.uniform(-1.9,1.9))
        block((x,y,2.11),(1.60,1.02,1.16))
        if y>5 and x>=38:
            for dx in (-.43,.43):
                dp_plate((x+dx,y,2.695),(.05,1.06,.023),dp_trim)
                for side in (-1,1):
                    dp_plate((x+dx,y+side*.517,2.14),(.049,.021,1.12),dp_trim)
    for x in ((30.5,36.5) if y<5 else (30.5,33.5,42.5,48.5)):
        mesh(press+'Gantry200',(x,y,0))
        for side in (-1,1):
            block((x,y+side*1.12,1.44),(.42,.16,2.88))
    if y<5:
        continue
    x0=50
    for side in (-1,1):
        dp_plate((x0+1.29,y+side*.835,1.721),(.18,.17,.412),dp_hazard)
    dp_plate((x0+1.29,y,1.89),(.18,1.87,.14),dp_trim)
for x,y in ((31,8),(33,8),(30.75,17.57),(47.3,31),(49.13,32.61),(29,30.68)):
    mesh('Trolley',(x,y,0),rng.uniform(-20,20),solid=True)

# Sealing heads hang inside steel frames. The rolls feed narrow ribbons
# down the front of the presses. The approach lanes stay open below.
for x,y in ((35,3.4),(38,20.75)):
    mesh(press+'StampFrame',(x,y,0))
    mesh(press+'StampHead',(x,y,3.37))
    for side in (-1,1):
        block((x,y+side*1.401,3.48),(1.94,.56,6.96))
        for k in (-.435,.435):
            dp_pipe((x+k,y+side*1.68,4.87),(x+k,y+side*1.92,4.87),.71,dp_trim)
            dp_pipe((x+k,y+side*1.91,4.87),(x+k,y+side*1.96,4.87),.31,dp_hazard)
            dp_pipe((x+k,y+side*1.955,4.87),(x+k,y+side*2.,4.87),.147)
            dp_plate((x+k+.33,y+side*1.79,3.62),(.036,.103,2.49),dp_hazard)
        dp_plate((x,y+side*1.70,2.39),(1.79,.16,.13),dp_trim)
    block((x,y,4.99),(1.95,2.31,3.32))
    for z in (5.76,6.01):
        dp_pipe((x-1.6,y,z),(x+1.6,y,z),.132,dp_oxide)
        for end in (-1,1):
            dp_pipe((x+1.6*end,y,z),(x+1.6*end,y,6.35),.132,dp_oxide)

# The main path crosses only the marked pedestrian lane. Framing the
# shutter here leaves the sight line from the impact point unobstructed.
for y in (15.12,16.88):
    for i in range(7):
        dp_plate((38.76+1.45*i,y,.006),(.91,.077,.009),dp_buff)
for x in (38,45):
    for t in (-1,1):
        dp_plate((x,t*.20+16,.009),(.56,.077,.009),dp_hazard,-t*38)
for x in (31,39,44):
    dp_plate((x,12.827,.99),(1.075,.046,.16),dp_oxide)
    for i in (-1,0,1):
        dp_plate((x+.261*i,12.855,.99),(.103,.018,.174),dp_buff,pitch=-24)
# Two tensioning drums and a return motor under the end of the landing belt.
for x in (28.851,46.13):
    dp_pipe((x,11.181,.946),(x,12.853,.946),.609,dp_trim)
    dp_pipe((x,12.86,.946),(x,13.009,.946),.422,dp_oxide)
    dp_pipe((x,13.009,.946),(x,13.14,.946),.22,dp_steel)
    block((x,12.94,.953),(.486,.37,.45))

zone('04 Dispatch/Wrapping bay')
# The extra 12 m bay is continuous with the existing packing floor.
# The return runs at 1.35 m cross the turntable. Stagger the loads
# so the incoming and the sealed shipment can be read from the catwalk.
for i in range(8):
    x=29+i*3
    mesh(service+'Roller300',(x,27.56,0))
    block((x,27.56,.675),(3,1.61,1.35))
    if i<2:
        mesh(press+'Drawn',(x,27.56,1.357))
    if i in (2,4,5,7):
        mesh('Cargo',(x,27.56,1.356),solid=True)
for x in (32,44):
    mesh(press+'Gantry200',(x,27.56,0),scale=(1,1,.96))
    for t in (-1,1):
        block((x,27.56+1.12*t,1.46),(.4,.16,2.92))
for x in (36.53,39.47):
    for y in (26.26,28.86):
        box((x,y,2.515),(.25,.25,5.03))
        dp_plate((x,y,.504),(.317,.317,.982),dp_hazard)
        for z in (.313,.637):
            dp_plate((x,y,z),(.32,.32,.109),dp_trim)
    dp_plate((x,27.56,4.917),(.346,2.94,.451),dp_oxide)
for y in (26.26,28.86):
    dp_plate((38,y,4.972),(3.23,.241,.332),dp_steel)
dp_pipe((38,27.56,1.353),(38,27.56,1.516),1.983,dp_trim)
mesh('Cargo',(38,27.56,1.519),22,solid=True)
for side in (-1,1):
    y=27.56+side*1.239
    dp_pipe((38,y,2.079),(38,y,4.882),.203,dp_trim)
    dp_pipe((38,y,2.32),(38,y,3.92),.427,dp_buff)
    dp_plate((38,y,4.588),(.649,.536,.262),dp_trim)
    block((38,y,3.44),(.441,.441,2.237))
dp_plate((38,27.56,4.808),(.652,2.76,.295))
dp_pipe((38,27.56,3.25),(38,27.56,4.762),.282,dp_trim)
dp_pipe((38,27.56,3.175),(38,27.56,3.291),1.294,dp_oxide)

# Loading door, segmented tracks, protective bollards and outgoing crates.
for y in (24.96,30.16):
    box((53.59,y,2.97),(.479,.307,5.94))
    box((52.72,y,.565),(.289,.281,1.13),dp_hazard)
    for z in (.58,.898):
        dp_plate((52.72,y,z),(.291,.284,.121),dp_trim)
for i in range(17):
    dp_plate((53.767,27.56,.19+.338*i),(.19,4.91,.331),dp_steel if i%4 else dp_trim)
dp_plate((53.56,27.56,5.947),(.51,5.62,.45),dp_oxide)
sign('OUTBOUND   /   04',(53.29,27.56,5.963),180,.263,white)
for i in range(5):
    for level in range((2,2,1,2,1)[i]):
        mesh('Cargo',(29.12+i*1.835,32.64,level*1.16),solid=True)
for x in (32,43,50):
    mesh('Extractor',(x,35.87,2.49),-90)
    for j in (0,1):
        mesh('RibPanel',(x-1.86+3.72*j,35.88,0),-90,scale=(1,.65,1.27))
for x in (32,44):
    hang(x,27.5,6.63,13.82,cold if x<40 else mint,4.32,radius=11,angle=44)
point((38,25.79,3.76),amber,1.54,6.91)
point((52,28,4),amber,1.28,7.36)

zone('04 Dispatch/Arrival belt')
for x in (30,43.46):hang(x,16,6.1,13.8,mint,3.8,shadow=x>40)
hang(36,9,6.3,12.2,cold,3.7,yaw=90,pitch=-57)
point((33,11,3.6),cold,.54,13)
point((48,14,3.1),amber,.79,10)
for x in [31,39,47]:dust((x,13,2.4),(8,9,4.4))
stage(3,(37,12,1.36),12)
supply(46.25,14.23)
mark('Landing',(37,12,1.36))


zone('04 Dispatch/Returns hall')
# Use real apertures to keep parallax on the matching conveyors. A separate
# lower roof and tungsten light distinguish the further side of the fire wall.
floor(11,26,15,33,0)
floor(11,26,15,33,10.5,dp_steel)
for y in (15,33):
    wall(11,y,26,y,0,10.5)
wall(11,15,11,33,0,10.5)
for lo,hi,y,belt,width,h in ((17.94,22.69,20.75,press+'TrackBase300',2.19,1.516),
                              (25.13,30.03,27.56,service+'Roller300',1.61,1.35)):
    mid=(hi+lo)/2
    wall(26,lo,26,hi,5.75,8.25)
    box((26,mid,5.64),(.55,hi-lo+.12,.38),dp_trim)
    for t in (lo+.08,hi-.08):
        box((26,t,2.77),(.47,.19,5.54))
        for z in (.5,.85,1.2):
            dp_plate((26.24,t,z),(.017,.19,.16),dp_hazard)
    for a,b in ((lo+.16,y-width/2),(y+width/2,hi-.16)):
        box((26,(a+b)/2,.60),(.23,b-a,1.2),dp_trim)
        dp_plate((26,(a+b)/2,1.2),(.34,b-a,.08),dp_hazard)
    # Segmented shutter, stopped halfway down on its guides.
    for i in range(5):
        dp_plate((26,mid,5.32-i*.19),(.113,hi-lo-.28,.184))
    dp_plate((26,mid,4.427),(.183,hi-lo-.19,.095),dp_hazard)
    for x in (14,17,20,23,26):
        mesh(belt,(x,y,0))
        block((x,y,h/2),(3,width,h))
        if x in (14,20,26):
            mesh('Cargo',(x,y,h+.01),solid=True)
    mesh(press+'StampFrame',(17,y,0))
    mesh(press+'StampHead',(17,y,3.55))
    mesh(press+'Gantry200',(23,y,0))
    dp_plate((11.78,y,h*.5),(1.44,width+.09,h),dp_trim)
    dp_plate((11.78,y,h+.058),(1.44,width+.11,.114),dp_oxide)
    mesh('Extractor',(11.12,y,2.84))
    hang(20.64,y,6.6,10.27,amber,4.3,radius=9,angle=46)
    point((24,y,3.12),amber,1.11,4.87)
for x in (15.67,21.64):
    mesh('Truss1200',(x,24,8.52),90,scale=(1.49,1,1))
    mesh('Pier600',(x,24,0))
    mesh('Pier600',(x,24,6),scale=(1,1,.46))
for z in (4.72,5.09,5.46):
    dp_pipe((11.67,15,z),(11.67,33,z),.23,dp_oxide)
# Plated compression bridge over the only marked crossing. The housings
# frame the office from the stairs without masking the supply station.
zone('04 Dispatch/Strap return')
for y in (14.33,17.67):
    box((40.21,y,2.19),(1.51,.94,4.38),dp_trim)
    for x in (39.43,40.99):
        for side in (-1,1):
            box((x,y+.44*side,2.2),(.172,.159,4.4))
        for z in (.86,2.26,3.66):
            dp_plate((x,y,z),(.216,.80,.172),dp_oxide)
    s=1 if y<16 else -1
    mesh('RibPanel',(40.21,y+s*.475,.48),90*s,scale=(.204,.40,.68))
    dp_pipe((40.21,y+s*.44,3.25),(40.21,y+s*.71,3.25),.82)
    dp_pipe((40.21,y+s*.71,3.25),(40.21,y+s*.76,3.25),.49,dp_hazard)
    for i in (-1,1):
        dp_pipe((40.21+i*.44,y,4.31),(40.21+i*.44,y,5.44),.27)
        dp_pipe((40.21+i*.44,y,5.44),(40.21+i*.44,16,5.44),.27,dp_oxide)
    for z in (.45,.77,1.09):
        dp_plate((39.289,y,z),(.04,.77,.148),dp_hazard)
    dp_plate((39.33,y,.764),(.12,.77,1.12),dp_trim)
for x in (39.43,40.99):
    box((x,16,4.21),(.25,4.41,.56))
dp_plate((40.21,16,4.36),(1.4,4.32,.29),dp_trim)
mesh('StripLight',(40.21,16,4.17),90)
point((40.21,16,3.75),cold,1.56,5.36)

zone('04 Dispatch/Undercroft')
floor(43,54,1,11,3.2,dp_steel)
for x in (44,47,50):
    mesh(press+'TrackBase300',(x,3.4,0))
    block((x,3.4,.758),(3,2.19,1.516))
    mesh(press+'Drawn',(x,3.4,1.53))
for y in (1.39,5.48,10.68):
    box((48.5,y,2.82),(11,.28,.36))
    for x in (43.28,48.51,53.42):
        box((x,y,1.38),(.23,.24,2.76))
        box((x,y,.18),(.37,.37,.36))
        dp_plate((x,y,2.56),(.43,.36,.176))
        for h in (.64,.98,1.32):
            dp_plate((x,y,h),(.231,.241,.15),dp_hazard)
for y,z,d in ((6.19,2.65,.24),(6.64,2.77,.16),(7,2.77,.16)):
    dp_pipe((43.31,y,z),(53.87,y,z),d,dp_trim)
    for x in (43.48,48.51,53.42):
        dp_plate((x,y,2.82),(.07,d+.06,.36),dp_oxide)
for x in (44.21,51.57):
    mesh('Cargo',(x,9.95,0),solid=True)
point((47,7.63,2.28),cold,.89,5.99)

zone('04 Dispatch/Office stair')
# True stair collision like the transfer stair. Single exposed risers
# are 160 mm, with a 280 mm going and a flush step onto the landing.
for i in range(20):
    y=16.6-(i+.5)*.28
    h=(i+1)*.16
    box((50.5,y,h/2),(2.4,.28,h))
    dp_plate((50.5,y+.101,h+.003),(2.37,.07,.005),dp_hazard if i%5==0 else dp_buff)
for x in (49.3,51.7):
    for i in range(6):
        y=16.6-i*1.12
        h=i*.64
        box((x,y,h+.51),(.076,.076,1.22),dp_trim)
        dp_plate((x,y,h+.21),(.136,.136,.128))
    for h in (.18,.65,1.12):
        dp_pipe((x,16.6,h),(x,11,h+3.2),.075,dp_hazard if h>1 else dp_steel)
    box((x,13.8,1.44),(6.31,.135,.29),yaw=-90,pitch=degrees(atan2(3.2,5.6)))
    for i in range(10):
        block((x,16.32-i*.56,.72+i*.32),(.12,.56,1.15))
for x in (47.4,52.78):
    dp_plate((x,16.36,.008),(.09,2.38,.009),dp_buff)
    for y in (17.08,17.74):
        dp_plate((x,y,.013),(.69,.111,.008),dp_hazard,42 if x<50 else -42)
for x in (48.5,50.5,52.5):
    dp_plate((x,18.48,.006),(1.6,.089,.009),dp_buff)
for y in (16.88,17.36):
    for s in (-1,1):
        dp_plate((50.5+s*.202,y,.01),(.568,.105,.009),dp_hazard,s*41)
mark('OfficeBase',(50.5,17.68,0),-90)
mark('OfficeTop',(50.5,10.15,3.2),-90)
mark('OfficeView',(47.8,9.96,3.2),119)
mark('OfficeStand',(47.38,5.74,3.2),-90)
point((50.5,14.95,2.81),amber,.88,4.38)

zone('04 Dispatch/Office facade')
# Cap the cabin under the existing service bridge at Y 10.74. The long
# glazed return has a low sill, leaving the consoles visible from Start3.
floor(43,54,1,11,7.3,dp_steel)
wall(43,1,49.5,1,3.2,3.9)
wall(50.5,1,54,1,3.2,3.9)
box((50,1.137,5.15),(1.095,.071,3.9))
wall(43,1,43,4,3.2,3.9)
wall(43,4,43,11,6.4,.7)
box((43,7.5,3.39),(.19,7,.38))
block((43,7.5,4.99),(.05,7,2.82))
dp_pane(43,7.5,4.99,7,2.82,180)
for y in (4,5.71,8.48,10.95):
    box((43,y,4.99),(.171,.094,2.88),dp_trim)
for z in (3.58,5.86,6.38):
    dp_plate((43,7.5,z),(.216,7,.082),dp_trim)
dp_plate((42.873,7.5,3.18),(.1,7,.554),dp_trim)
sign('SHIFT OFFICE   /   04',(42.81,7.5,3.18),180,.295,white)
wall(43,11,54,11,6.14,.96)
for a,b in ((43,49),(52,54)):
    x=(a+b)/2
    box((x,11,3.54),(b-a,.182,.68))
    block((x,11,5.01),(b-a,.05,2.26))
    dp_pane(x,11,5.01,b-a,2.26,90)
    for z in (3.88,5.84,6.14):
        dp_plate((x,11,z),(b-a,.229,.08),dp_trim)
for x in (45.02,47.02,53.79):
    box((x,11,5.01),(.075,.146,2.26),dp_trim)
for x in (49,52):
    box((x,11,4.67),(.157,.283,2.94))
    for z in (3.61,4.02,4.43):
        dp_plate((x,11.148,z),(.131,.016,.213),dp_hazard)
dp_plate((50.5,11,6.138),(3.16,.33,.15),dp_trim)
dp_plate((50.5,11.174,6.578),(3.22,.13,.642),dp_trim)
sign('BYPASS',(50.5,11.253,6.578),90,.31,amber)
dp_plate((46,11.104,3.45),(5.92,.1,.567),dp_trim)
sign('SHIFT OFFICE',(46,11.173,3.45),90,.331,white)
plaque('Dispatch',(53.76,16,5.6),180,5.6)
mesh('Extractor',(43.152,2.624,5.442))

def dp_in(x,y,z=0):
    return x,y,3.2+z


zone('04 Dispatch/Shift office')
inspection_pair(dp_in(45.78,4.64,0),-90,'ShiftScreen0','ShiftScreen1')
inspection_pair(dp_in(47.80,4.64,0),-90,'ShiftScreen2')
for x in (44.41,49.05,49.78):
    mesh('/Game/Kits/Field/ToolCabinet',dp_in(x,4.4,0),90,solid=True)
prop('Flask',dp_in(44.415,4.61,.85))
prop('EnamelCup',dp_in(49.031,4.488,.82),-34)
mesh('/Game/Kits/ShiftDesk/DeskPhone',dp_in(49.78,4.48,.76),90)
mark('Phone',dp_in(49.78,4.48,1))
point(dp_in(49.79,4.91,1.66),amber,.84,2.4)
for x in (45.78,47.8):
    # Utility loom from the ceiling raceway to the rear of the dual consoles.
    dp_pipe(dp_in(x,3.601,.527),dp_in(x,3.601,3.737),.056,dp_trim)
    dp_pipe(dp_in(x,3.601,.527),dp_in(x,3.94,.527),.072,dp_trim)
    for z in (.87,1.96,3.05):
        dp_plate(dp_in(x,3.60,z),(.105,.077,.034))
dp_plate(dp_in(47.283,3.60,3.79),(7.92,.17,.219),dp_trim)

# The back wall tracks cartons for the batch waiting behind the shutter.
# The same three red tabs turn up in the tray below the disconnected CRT.
for x in (45,45.79,46.58,47.37,48.16):
    mesh('/Game/Kits/Field/ToolCabinet',dp_in(x,1.58,0),solid=True)
dp_plate(dp_in(46.575,1.58,.793),(3.956,.714,.066),dp_trim)
dp_plate(dp_in(46.575,1.171,2.229),(3.97,.124,1.939),dp_trim)
dp_plate(dp_in(46.575,1.246,2.229),(3.848,.04,1.822))
sign('OUTBOUND   /   NIGHT SHIFT',dp_in(46.575,1.29,2.926),90,.194,white)
for i in range(6):
    x=45.09+i*.598
    for z in (1.634,2.024,2.414):
        dp_plate(dp_in(x,1.298,z),(.507,.043,.249),dp_buff)
        dp_plate(dp_in(x,1.33,z+.042),(.304,.026,.025),dp_trim)
        dp_plate(dp_in(x+.036,1.33,z-.044),(.212,.026,.021),dp_trim)
        dp_plate(dp_in(x-.187,1.326,z-.037),(.054,.025,.085),dp_oxide if i in (0,1,2) and z==2.024 else dp_trim)
for i in range(10):
    x=44.807+i*.091
    h=.328+sin(i*4.29)*.016
    dp_plate(dp_in(x,1.543,.826+h/2),(.087,.25,h),dp_oxide if i%4==0 else dp_trim)
    dp_plate(dp_in(x,1.674,1.034),(.052,.012,.104),dp_buff)
for i in range(3):
    dp_plate(dp_in(47.802,1.561,.89+i*.113),(.463,.361,.094),dp_buff)
    dp_plate(dp_in(47.802,1.561,.845+i*.113),(.496,.383,.019),dp_oxide)
    dp_plate(dp_in(47.676,1.765,.871+i*.113),(.106,.022,.059),dp_oxide)

# Dot matrix printer with the final folds of a perforated manifest and its
# carbon copy still hanging over the pass-through counter.
dp_plate(dp_in(46.09,10.505,1.065),(1.605,.76,.105),dp_trim)
block(dp_in(46.09,10.511,.56),(1.593,.753,1.12))
for x in (45.412,46.761):
    for y in (10.235,10.745):
        dp_plate(dp_in(x,y,.514),(.063,.061,1.028))
dp_plate(dp_in(46.389,10.538,1.242),(.691,.464,.25),dp_buff)
dp_plate(dp_in(46.389,10.538,1.352),(.694,.467,.056),dp_trim)
dp_pipe(dp_in(46.089,10.538,1.384),dp_in(46.688,10.538,1.384),.081,dp_trim)
for y,z,pitch in ((10.41,1.451,12),(10.187,1.346,41),(10.062,1.107,81)):
    dp_plate(dp_in(46.369,y,z),(.292,.31,.008),dp_buff,90,pitch)
for j in range(6):
    dp_plate(dp_in(46.369,10.047+j*.0045,1.053+j*.026),(.203,.009,.006),dp_trim)
dp_plate(dp_in(45.642,10.462,1.143),(.376,.27,.045),dp_oxide,11)
dp_plate(dp_in(45.642,10.462,1.171),(.343,.242,.011),dp_buff,11)
dp_plate(dp_in(46.575,1.326,1.406),(1.72,.046,.16),dp_trim)
sign('016    /    HOLD',dp_in(46.575,1.36,1.406),90,.118,white)

# Two side tables give each operator writing space beside the high CRT
# console. Keep both tower faces, their leads and the paper trays
# below the view through the office windows.
def dp_return(x,side,end):
    def at(u,v,z):
        return dp_in(x+u*side,v,z)

    mid=(4.8+end)*.5
    depth=end-4.8
    block(at(0,mid,.39),(.65,depth,.78))
    dp_plate(at(0,mid,.746),(.65,depth,.068),dp_buff)
    dp_plate(at(0,mid,.732),(.662,depth+.012,.021),dp_oxide)
    dp_plate(at(0,mid,.682),(.60,depth-.08,.06),dp_trim)
    for u in (-.26,.26):
        for v in (4.88,end-.08):
            dp_plate(at(u,v,.33),(.045,.045,.66))
            dp_plate(at(u,v,.03),(.056,.056,.06),dp_trim)
        dp_plate(at(u,mid,.217),(.033,depth-.14,.035))
    # A beige tower with paired drives, a vent grille and a recessed switch.
    block(at(.10,5.17,1.015),(.248,.477,.47))
    dp_plate(at(.10,5.17,1.015),(.248,.477,.47),dp_buff)
    dp_plate(at(.10,5.414,1.014),(.219,.017,.441),dp_trim)
    for h in (1.121,1.186):
        dp_plate(at(.10,5.427,h),(.195,.019,.055),dp_buff)
        dp_plate(at(.117,5.438,h+.006),(.134,.006,.011),dp_trim)
    for i in range(6):
        dp_plate(at(.10,5.426,.835+i*.023),(.19,.012,.009),dp_buff)
    dp_pipe(at(.159,5.415,1.016),at(.159,5.44,1.016),.038,dp_buff)
    dp_plate(at(.049,5.427,1.017),(.036,.012,.012),dp_hazard)
    # Separate power and data leads leave the back plate. One drops to
    # a floor socket, the other loops onto the terminal's rear casing.
    dp_plate(at(.147,4.87,.074),(.108,.102,.148),dp_trim)
    for path_pts,mat in (
        ((at(.15,4.94,.97),at(.15,4.859,.95),at(.147,4.867,.781),
          at(.147,4.87,.145)),dp_trim),
        ((at(.05,4.94,1.16),at(.05,4.819,1.139),at(.197,4.679,.916),
          at(.307,4.505,.883),at(.307,4.221,1.248),at(1.09 if side>0 else .60,4.219,1.32)),dp_oxide)):
        for a,b in zip(path_pts,path_pts[1:]):
            dp_pipe(a,b,.018,mat)
    dp_pipe(at(.147,4.87,.781),at(.147,4.87,.79),.059,dp_trim)
    # The check sheet is clipped to a fibreboard pad. One operator has
    # put the pencil back in the tin, the other left it across the lines.
    dp_plate(at(.049,5.793,.789),(.337,.264,.018),dp_oxide)
    dp_plate(at(.049,5.793,.802),(.302,.235,.009),dp_buff)
    dp_plate(at(-.097,5.793,.811),(.039,.094,.015))
    for j in range(7):
        dp_plate(at(-.044+j*.029,5.797,.808),(.005,.135+.019*(j%3),.002),dp_trim)
    for j in range(3):
        dp_plate(at(-.044+j*.029,5.706,.808),(.011,.013,.002),dp_oxide)
    dp_pipe(at(-.168,5.471,.781),at(-.168,5.471,.89),.097,dp_oxide)
    dp_pipe(at(-.168,5.471,.89),at(-.168,5.471,.894),.082,dp_trim)
    for j in (-1,0,1):
        dp_pipe(at(-.168+j*.021,5.471,.89),at(-.168+j*.044,5.457,.982-j*.017),
                .012,dp_buff if j else dp_hazard)
    if side>0:
        dp_pipe(at(.067,5.719,.814),at(.175,5.859,.814),.012,dp_hazard)
    else:
        for i in range(3):
            dp_plate(at(.026,6.238,.792+i*.03),(.382,.301,.024),dp_trim)
            dp_plate(at(.026,6.232,.807+i*.03),(.357,.279,.006),dp_buff)
            dp_plate(at(.223,6.149+i*.065,.802+i*.03),(.05,.041,.013),dp_oxide)


dp_return(43.86,1,6.084)
dp_return(49.17,-1,6.59)


# The typists' chairs are pushed aside, leaving the screens reachable.
def dp_seat(x,y,a):
    c,s=cos(radians(a)),sin(radians(a))
    def at(i,j,k):
        return dp_in(x+i*c-j*s,y+i*s+j*c,k)
    dp_pipe(at(0,0,.079),at(0,0,.28),.091,dp_trim)
    dp_pipe(at(0,0,.28),at(0,0,.462),.057)
    for j in range(5):
        t=radians(72*j)
        i,k=.248*cos(t),.248*sin(t)
        dp_pipe(at(0,0,.146),at(i,k,.069),.043)
        dp_pipe(at(i,k,.003),at(i,k,.071),.068,dp_trim)
    dp_plate(at(0,0,.451),(.474,.484,.063),dp_trim,a)
    dp_plate(at(0,0,.508),(.47,.48,.058),dp_oxide,a)
    for j in (-.13,.13):
        dp_plate(at(.212,j,.72),(.033,.035,.559),dp_trim,a)
    dp_plate(at(.183,0,.923),(.095,.49,.332),dp_oxide,a)
    dp_plate(at(.239,0,.93),(.021,.455,.289),dp_trim,a)
    dp_plate(at(.252,0,.853),(.118,.008,.047),dp_buff,a)
    block(at(0,0,.268),(.505,.5,.536),a)
    block(at(.19,0,.814),(.112,.49,.552),a)


dp_seat(44.152,7.276,68)
dp_seat(48.314,5.285,64)
dp_seat(45.65,9.573,-77)
for x,y,a in ((48.093,5.339,29),(47.83,5.661,95),(47.40,6.246,37),(46.425,8.094,122)):
    dp_plate(dp_in(x,y,.009),(.201,.303,.009),dp_buff,a)
    for k in range(4):
        t=k*.028
        dp_plate(dp_in(x+t*sin(radians(a)),y-t*cos(radians(a)),.015),(.144,.007,.003),dp_trim,a)

hang(46.43,5.65,6.636,7.10,mint,2.35,radius=5.1,angle=46)
point(dp_in(46.65,2.267,2.719),amber,.97,3.956)
mesh('Breaker',dp_in(53.85,7.36,.74),180,key='BypassSwitch')
plaque('Note',dp_in(53.81,6.16,1.54),180,1.36)
sign('CONVEYOR  /  BYPASS',dp_in(53.79,7.39,2.36),180,.21,mint)
lamp(dp_in(52,6,3.60),amber,4.7,6,52,15,-52,True)
point(dp_in(49,4,1.7),mint,.78,4.5)
point(dp_in(50.5,10,2.4),amber,1.4,5)

locker(51.55,1.76,3.2,90)
locker(52.47,1.76,3.2,90)

# A folded drawing taped to the one screen that went dark. The parent's
# lunch tin is still closed on the counter by the punched shift tickets.
dp_plate(dp_in(48.28,4.677,1.443),(.279,.008,.227),dp_buff)
for x in (48.192,48.364):
    dp_plate(dp_in(x,4.684,1.55),(.051,.008,.034),dp_hazard,pitch=11)
dp_plate(dp_in(48.296,4.683,1.36),(.213,.004,.014),dp_trim)
for x in (48.2,48.292):
    dp_plate(dp_in(x,4.684,1.398),(.006,.006,.078),dp_oxide)
for x,s in ((48.22,1),(48.27,-1)):
    dp_plate(dp_in(x,4.685,1.452),(.082,.005,.009),dp_oxide,pitch=39*s)
dp_plate(dp_in(48.246,4.685,1.388),(.019,.005,.039),dp_trim)
dp_pipe(dp_in(48.368,4.681,1.498),dp_in(48.368,4.689,1.498),.041,dp_hazard)
for x,h in ((48.325,.069),(48.367,.041)):
    dp_plate(dp_in(x,4.684,1.365+h/2),(.009,.005,h),dp_trim)
    dp_plate(dp_in(x,4.685,1.365+h*.64),(.031,.005,.006),dp_trim,pitch=9)
    dp_pipe(dp_in(x,4.681,1.374+h),dp_in(x,4.689,1.374+h),.019,dp_trim)
dp_plate(dp_in(46.43,1.57,.907),(.337,.212,.162),dp_oxide)
dp_plate(dp_in(46.43,1.57,.999),(.349,.224,.022),dp_trim)
for x in (46.36,46.50):
    dp_plate(dp_in(x,1.57,1.036),(.015,.02,.057),dp_trim)
dp_plate(dp_in(46.43,1.57,1.061),(.156,.019,.016),dp_trim)
for x in (46.31,46.55):
    dp_plate(dp_in(x,1.684,.962),(.028,.014,.068),dp_buff)

zone('04 Dispatch/Bypass')
split(54,0,36,14,16,3.52)
box((54,16,1.78),(.18,3.48,3.56),'M_Steel',True,key='Bypass')
sign('04    /    GOODS IN',(53.77,16,3.87),180,.29,mint)
point((52,16,3.32),mint,1.86,6)
