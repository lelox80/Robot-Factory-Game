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


zone('04 Dispatch/Arrival belt')
floor(26,54,0,36,0)
floor(26,54,0,36,14,'M_Steel')
split(26,0,36,14,12,4.8,5,8.8)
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
    x0=41 if y<5 else 50
    for side in (-1,1):
        dp_plate((x0+1.29,y+side*.835,1.721),(.18,.17,.412),dp_hazard)
    dp_plate((x0+1.29,y,1.89),(.18,1.87,.14),dp_trim)
for x,y in ((31,8),(33,8),(30.75,17.7),(47.3,31),(49.13,32.61),(41,18)):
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
    for i in range(10):
        dp_plate((38.76+1.45*i,y,.006),(.91,.077,.009),dp_buff)
for x in (38,47,51.57):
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
for x in [30,41]:hang(x,16,6.1,12.2,mint,3.8,shadow=x==41)
hang(36,9,6.3,12.2,cold,3.7,yaw=90,pitch=-57)
point((33,11,3.6),cold,.54,13)
point((48,14,3.1),amber,.79,10)
for x in [31,39,47]:dust((x,13,2.4),(8,9,4.4))
stage(3,(37,12,1.36),12)
supply(46.25,14.23)
mark('Landing',(37,12,1.36))

zone('04 Dispatch/Office facade')
# A second sight line through the end wall catches the monitors from
# the landing. The sill and fixed glass still close the machine side.
wall(43,11,54,11,2.75,1.65)
# Trim the office partition around the structural pier at (50, .6).
wall(43,1,49.5,1,0,4.4)
wall(50.5,1,54,1,0,4.4)
box((50,1.137,2.2),(1.095,.071,4.4))
split(43,1,11,4.4,6.12,3.54,1.08,1.76)
block((43,6.12,1.965),(.096,3.54,1.77))
for y in (5.5,6.74):
    dp_plate((43,y,1.97),(.152,.065,1.76),dp_trim)
dp_plate((43,6.12,1.084),(.399,3.54,.08))
dp_plate((42.84,8.924,3.24),(.078,3.94,.557),dp_trim)
sign('SHIFT OFFICE',(42.785,8.924,3.24),180,.307,white)
floor(43,54,1,11,4.64,'M_Steel')
for x in (44,46,48):
    box((x,11,.59),(2,.18,1.18))
    box((x,11,1.95),(.07,.08,1.55))
    dp_plate((x,11,2.52),(2,.111,.075),dp_trim)
    dp_plate((x,11,1.186),(2,.258,.074))
wall(52,11,54,11,0,2.75)
sign('SHIFT OFFICE',(46,11.17,3.4),90,.38,white)
plaque('Dispatch',(53.76,16,5.6),180,5.6)
# Frames and transom at the open office entrance. Maintain the clear
# centre at X=50.5 and leave the caller's telephone and bypass in place.
for x in (49,52):
    box((x,11,1.364),(.16,.29,2.728))
    dp_plate((x,11.153,1.283),(.13,.01,.309),dp_hazard)
dp_plate((50.5,11,2.75),(3.16,.33,.15),dp_trim)
mesh('Extractor',(43.152,2.624,2.242))
mesh('RibPanel',(43.15,9.43,0),scale=(1,.72,1))

zone('04 Dispatch/Shift office')
inspection_pair((45.78,4.64,0),-90,'ShiftScreen0','ShiftScreen1')
inspection_pair((47.80,4.64,0),-90,'ShiftScreen2')
for x in (44.41,49.05,49.78):
    mesh('/Game/Kits/Field/ToolCabinet',(x,4.4,0),90,solid=True)
prop('Flask',(44.415,4.61,.85))
prop('EnamelCup',(49.031,4.488,.82),-34)
mesh('/Game/Kits/ShiftDesk/DeskPhone',(49.78,4.48,.76),90)
mark('Phone',(49.78,4.48,1))
point((49.79,4.91,1.66),amber,.84,2.4)
for x in (45.78,47.8):
    # Utility loom from the ceiling raceway to the rear of the dual consoles.
    dp_pipe((x,3.601,.527),(x,3.601,4.194),.056,dp_trim)
    dp_pipe((x,3.601,.527),(x,3.94,.527),.072,dp_trim)
    for z in (.87,1.96,3.05):
        dp_plate((x,3.60,z),(.105,.077,.034))
dp_plate((47.283,3.60,4.30),(7.92,.17,.219),dp_trim)

# The back wall tracks cartons for the batch waiting behind the shutter.
# The same three red tabs turn up in the tray below the disconnected CRT.
for x in (45,45.79,46.58,47.37,48.16):
    mesh('/Game/Kits/Field/ToolCabinet',(x,1.58,0),solid=True)
dp_plate((46.575,1.58,.793),(3.956,.714,.066),dp_trim)
dp_plate((46.575,1.171,2.229),(3.97,.124,1.939),dp_trim)
dp_plate((46.575,1.246,2.229),(3.848,.04,1.822))
sign('OUTBOUND   /   NIGHT SHIFT',(46.575,1.29,2.926),90,.194,white)
for i in range(6):
    x=45.09+i*.598
    for z in (1.634,2.024,2.414):
        dp_plate((x,1.298,z),(.507,.043,.249),dp_buff)
        dp_plate((x,1.33,z+.042),(.304,.026,.025),dp_trim)
        dp_plate((x+.036,1.33,z-.044),(.212,.026,.021),dp_trim)
        dp_plate((x-.187,1.326,z-.037),(.054,.025,.085),dp_oxide if i in (0,1,2) and z==2.024 else dp_trim)
for i in range(10):
    x=44.807+i*.091
    h=.328+sin(i*4.29)*.016
    dp_plate((x,1.543,.826+h/2),(.087,.25,h),dp_oxide if i%4==0 else dp_trim)
    dp_plate((x,1.674,1.034),(.052,.012,.104),dp_buff)
for i in range(3):
    dp_plate((47.802,1.561,.89+i*.113),(.463,.361,.094),dp_buff)
    dp_plate((47.802,1.561,.845+i*.113),(.496,.383,.019),dp_oxide)
    dp_plate((47.676,1.765,.871+i*.113),(.106,.022,.059),dp_oxide)

# Dot matrix printer with the final folds of a perforated manifest and its
# carbon copy still hanging over the pass-through counter.
dp_plate((46.09,10.505,1.065),(1.605,.76,.105),dp_trim)
block((46.09,10.511,.56),(1.593,.753,1.12))
for x in (45.412,46.761):
    for y in (10.235,10.745):
        dp_plate((x,y,.514),(.063,.061,1.028))
dp_plate((46.389,10.538,1.242),(.691,.464,.25),dp_buff)
dp_plate((46.389,10.538,1.352),(.694,.467,.056),dp_trim)
dp_pipe((46.089,10.538,1.384),(46.688,10.538,1.384),.081,dp_trim)
for y,z,pitch in ((10.41,1.451,12),(10.187,1.346,41),(10.062,1.107,81)):
    dp_plate((46.369,y,z),(.292,.31,.008),dp_buff,90,pitch)
for j in range(6):
    dp_plate((46.369,10.047+j*.0045,1.053+j*.026),(.203,.009,.006),dp_trim)
dp_plate((45.642,10.462,1.143),(.376,.27,.045),dp_oxide,11)
dp_plate((45.642,10.462,1.171),(.343,.242,.011),dp_buff,11)
dp_plate((46.575,1.326,1.406),(1.72,.046,.16),dp_trim)
sign('016    /    HOLD',(46.575,1.36,1.406),90,.118,white)

# The seat is parked at the dark tube. All three live screens have
# an unobstructed view at 1.10 m. A second seat was pushed aside.
def dp_seat(x,y,a):
    c,s=cos(radians(a)),sin(radians(a))
    def at(i,j,k):
        return (x+i*c-j*s,y+i*s+j*c,k)
    for i in (-1,1):
        for j in (-1,1):
            dp_plate(at(i*.186,j*.21,.233),(.033,.033,.466),dp_trim,a)
        dp_plate(at(.186,i*.21,.685),(.035,.035,.491),dp_trim,a)
    dp_plate(at(0,0,.47),(.526,.502,.061),dp_oxide,a)
    dp_plate(at(.186,0,.831),(.058,.493,.251),dp_oxide,a)
    block(at(0,0,.246),(.523,.5,.492),a)
    block(at(.186,0,.709),(.058,.493,.493),a)


dp_seat(48.937,5.17,79)
dp_seat(46.049,8.887,-129)
for x,y,a in ((48.093,5.339,29),(47.83,5.661,95),(47.40,6.246,37),(46.425,8.094,122)):
    dp_plate((x,y,.009),(.201,.303,.009),dp_buff,a)
    for k in range(4):
        t=k*.028
        dp_plate((x+t*sin(radians(a)),y-t*cos(radians(a)),.015),(.144,.007,.003),dp_trim,a)

hang(46.43,5.65,3.436,4.44,mint,2.35,radius=5.1,angle=46)
point((46.65,2.267,2.719),amber,.97,3.956)
mesh('Breaker',(53.85,7.36,.74),180,key='BypassSwitch')
plaque('Note',(53.81,6.16,1.54),180,1.36)
sign('CONVEYOR  /  BYPASS',(53.79,7.39,2.36),180,.21,mint)
lamp((52,6,3.67),amber,4.7,6,52,15,-52,True)
point((49,4,1.7),mint,.78,4.5)
point((50.5,10,2.4),amber,1.4,5)
locker(44,8.45,0,0)
locker(44,9.37,0,0)
split(54,0,36,14,16,3.52)
box((54,16,1.78),(.18,3.48,3.56),'M_Steel',True,key='Bypass')
sign('04    /    GOODS IN',(53.77,16,3.87),180,.29,mint)
point((52,16,3.32),mint,1.86,6)
