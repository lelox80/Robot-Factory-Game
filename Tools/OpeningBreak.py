"""An unfinished meal outside the timekeeper's window.
Furniture and interactions in metres. Only large pieces obstruct the player.
"""
zone('02 Personnel/Interrupted break')
trim='/Game/Kits/Entry/M_Trim'
linen='/Game/Kits/Entry/M_Paper'
rust='/Game/Kits/Entry/M_Binder'
brass='/Game/Kits/Entry/M_Cable'
black='/Game/Kits/Entry/M_Display'
steel='M_Steel'
cyl='/Engine/BasicShapes/Cylinder'
jamb='/Game/Kits/Hardware/M_Jamb'
leaf='/Game/Kits/Hardware/M_Leaf'
nickel='/Game/Kits/Hardware/M_Lever'


def detail(p,d,m=steel,a=0,tilt=0):
    box(p,d,m,False,a,pitch=tilt)


def disc(p,diameter,h,m,vertical=False):
    mesh(cyl,p,scale=(diameter,diameter,h),material=m,pitch=90 if vertical else 0)


def stem(a,b,d,m=trim):
    x,y,z=(j-i for i,j in zip(a,b))
    mesh(cyl,tuple((i+j)/2 for i,j in zip(a,b)),degrees(atan2(y,x)),
         (d,d,hypot(hypot(x,y),z)+.003),material=m,pitch=degrees(atan2(z,hypot(x,y)))-90)


# Both 6 m utility racks terminate in wall-mounted return headers. Socket
# centres follow DispatchKitBuild.UtilityRun, rotated onto opposite walls.
for start,y,side,z in ((3.,-7.89,1,2.7),(.17,4.86,-1,2.77)):
    for sign,x in ((-1,start),(1,start+6)):
        header=x+.084*sign
        detail((header,y+.309*side,z+.625),(.207,.708,1.346),jamb)
        detail((header,y+.67*side,z+.625),(.142,.046,1.231),leaf)
        for depth,h,d in ((.36,.275,.44),(.28,.76,.30),(.25,1.09,.18)):
            yy=y+side*depth
            stem((x-.093*sign,yy,z+h),(x+.037*sign,yy,z+h),d+.053,jamb)
        for h in (.101,1.15):
            detail((header,y+.703*side,z+h),(.041,.025,.041),nickel)
for x in (3.85,8.48):
    # Continue the high heating circuit into the wall at both ends.
    stem((x,-7.96,3.81),(x,-7.756,3.81),.147,jamb)
    stem((x,4.76,3.023),(x,4.76,2.846),.139,jamb)
    stem((x,4.76,2.856),(x,4.977,2.856),.106,jamb)
    stem((x,4.837,2.856),(x,4.966,2.856),.202,jamb)

# Sealed fire door. Only the lever moves. The existing fallen load is
# visible through the aperture, while the full collision slab stays shut.
zone('02 Personnel/Blocked door')
block((12,1.14,1.224),(.154,1.44,2.448))
mark('InnerDoor',(11.925,1.14,1.61),180)
detail((11.981,1.14,.663),(.134,1.34,1.31),leaf)
detail((11.981,1.14,2.128),(.134,1.34,.496),leaf)
for y in (.676,1.604):
    detail((11.981,y,1.599),(.134,.412,.562),leaf)
for y in (.428,1.852):
    detail((11.916,y,1.226),(.253,.126,2.452),jamb)
    detail((11.793,y,1.225),(.03,.064,2.406),leaf)
    for z in (.237,1.182,2.194):
        disc((11.774,y,z),.029,.013,nickel,True)
detail((11.916,1.14,2.431),(.249,1.553,.126),jamb)
for z in (1.31,1.896):
    detail((11.901,1.14,z),(.122,.623,.059),jamb)
for y in (.862,1.418):
    detail((11.901,y,1.603),(.122,.058,.527),jamb)
    for z in (1.309,1.896):
        disc((11.838,y,z),.021,.009,nickel,True)
for y in (.997,1.282):
    detail((12.023,y,1.605),(.018,.012,.558),trim)
for z in (.267,1.329,2.146):
    detail((11.897,.556,z),(.048,.151,.093),jamb)
    stem((11.865,.492,z-.081),(11.865,.492,z+.081),.058,nickel)
detail((11.896,1.14,.197),(.042,1.227,.282),jamb)
for y in (.592,1.688):
    for z in (.093,.3):
        disc((11.873,y,z),.019,.008,nickel,True)
# Recessed lock case, keyway, fixed spindle and moving return grip. The
# grip points along -Y, so a negative roll pushes its free end down.
detail((11.895,1.627,1.074),(.048,.142,.365),jamb)
disc((11.851,1.627,1.134),.113,.047,nickel,True)
disc((11.824,1.627,1.134),.079,.016,trim,True)
stem((11.824,1.627,1.134),(11.747,1.627,1.134),.052,nickel)
disc((11.863,1.627,.977),.066,.022,nickel,True)
disc((11.849,1.627,.982),.023,.008,black,True)
detail((11.848,1.627,.968),(.008,.01,.025),black)
for z in (.916,1.231):
    disc((11.869,1.627,z),.019,.01,nickel,True)
pivot=mark('InnerPivot',(11.749,1.627,1.134))
for name,p,d,mat in (
        ('InnerHandle',(11.749,1.5085,1.134),(.042,.237,.048),nickel),
        ('InnerHeel',(11.749,1.627,1.134),(.051,.057,.058),nickel),
        ('InnerReturn',(11.775,1.39,1.134),(.084,.038,.046),nickel),
        ('InnerBand',(11.749,1.574,1.134),(.045,.013,.052),trim)):
    handle=box(p,d,mat,False,key=name)
    keep=u.AttachmentRule.KEEP_WORLD
    assert handle.attach_to_actor(pivot,'',keep,keep,keep,False),name

zone('02 Personnel/Interrupted break')
# Two joined melamine leaves, metal lip, welded trestles and rubber feet.
tx,ty,top=4.14,2.50,.795
block((tx,ty,top/2),(1.04,2.04,top))
detail((tx,ty,.758),(1.04,2.04,.061),rust)
for s in (-1,1):
    detail((tx,ty+s*.503,.788),(1.017,1.001,.014),linen)
    detail((tx+s*.399,ty,.699),(.038,1.86,.089),trim)
    y=ty+s*.78
    detail((tx,y,.686),(.97,.071,.11),steel)
    detail((tx,y,.126),(.92,.053,.058),trim)
    for x in (tx-.39,tx+.39):
        stem((x,y,.035),(x,y,.699),.058)
        disc((x,y,.021),.085,.042,black)


def diner_chair(x,y,yaw,down=False):
    # The overturned chair rests on the back rail. Give the tilted frame
    # a low blocker so the player cannot pass right through the seat.
    a=radians(yaw)
    def part(i,j,k,w,d,h,m):
        if down:
            i,k,w,h=k,.25-i,h,w
        detail((x+i*cos(a)-j*sin(a),y+i*sin(a)+j*cos(a),k),(w,d,h),m,yaw)
    for side in (-1,1):
        for i in (-.202,.202):
            part(i,side*.206,.225,.034,.034,.45,trim)
            part(i,side*.206,.019,.042,.042,.038,black)
        part(.202,side*.206,.653,.034,.034,.448,trim)
        part(0,side*.206,.16,.41,.026,.026,steel)
    part(0,0,.457,.49,.488,.054,rust)
    part(.206,0,.788,.062,.479,.206,rust)
    for j in (-.201,.201):
        part(.242,j,.788,.013,.024,.024,steel)
    if down:
        block((x+.445*cos(a),y+.445*sin(a),.247),(.89,.49,.494),yaw)
    else:
        block((x,y,.24),(.48,.48,.48),yaw)
        block((x+.206*cos(a),y+.206*sin(a),.674),(.064,.46,.424),yaw)


diner_chair(3.30,2.46,161)
diner_chair(4.10,3.682,94)
diner_chair(4.24,1.407,-98,True)

# The last move was a double. Domino faces, pips and the three tags from
# the attendance rack share the same room batches as the furnishings.
def domino(x,y,a,left,right):
    u,v=cos(radians(a)),sin(radians(a))
    detail((x,y,top+.011),(.112,.055,.022),trim,a)
    detail((x,y,top+.022),(.002,.049,.0015),linen,a)
    for side,count in ((-1,left),(1,right)):
        for i,j in {1:[(0,0)],2:[(-1,-1),(1,1)],3:[(-1,-1),(0,0),(1,1)],
                    4:[(-1,-1),(1,1),(1,-1),(-1,1)]}[count]:
            w,d=.028*side+.014*i,.014*j
            disc((x+w*u-d*v,y+w*v+d*u,top+.0225),.0085,.0018,linen)


for i,(l,r) in enumerate(((1,3),(3,2),(2,4))):
    domino(tx-.13,ty-.21+i*.118,90,l,r)
domino(tx-.13,ty+.12,0,4,4)
domino(tx+.141,ty+.288,-14,2,1)
for x,y,a in ((4.1,3.174,7),(4.221,3.17,-2),(3.835,2.714,94)):
    detail((x,y,top+.012),(.055,.112,.024),trim,a)
for x,y,a,m in ((3.803,2.189,12,linen),(4.433,3.293,74,brass),(4.492,1.739,-21,brass)):
    detail((x,y,top+.009),(.088,.16,.018),trim,a)
    detail((x,y,top+.019),(.082,.154,.004),m,a)
    disc((x-.052*sin(radians(a)),y+.052*cos(radians(a)),top+.022),.017,.0025,black)
    detail((x,y,top+.022),(.059,.013,.002),trim,a)

# All cups retain the existing grab and throw mechanics. The fallen cup
# lies handle-up. Its spill remains on the surface if the player takes it.
prop('EnamelCup',(3.844,2.982,top+.060),157)
prop('Flask',(4.478,2.960,top+.090),29)
mesh('/Game/Kits/Field/EnamelCup',(4.238,1.700,top+.058),12,
     key='BreakSpill',pitch=90)
for x,y,w,d in ((4.091,1.672,.231,.163),(4.01,1.603,.165,.203),
                (4.063,1.544,.104,.129),(3.935,1.879,.021,.017),(3.939,1.696,.046,.048)):
    mesh(cyl,(x,y,top+.002),scale=(w,d,.002),material=black)
detail((4.055,1.478,.762),(.046,.005,.066),black)
for x,y,w,d in ((4.06,1.345,.19,.12),(4.022,1.425,.173,.086),(4.095,1.293,.043,.039)):
    mesh(cyl,(x,y,.003),scale=(w,d,.004),material=black)

# A low suspended task light defines the warm pool of light.
hang(tx,ty,2.673,4.2,(1.,.693,.384),3.06,radius=3.92,angle=46,shadow=True)

# Canteen counter between the last locker and the coat pegs. The cabinet
# stops short of both neighbours so their doors remain usable.
cx,cy=11.424,-1.272
block((cx,cy,.463),(.842,2.52,.926))
detail((cx+.033,cy,.063),(.70,2.37,.126),trim)
detail((cx+.014,cy,.489),(.743,2.448,.746),steel)
detail((cx,cy,.876),(.842,2.52,.08),trim)
detail((cx,cy,.913),(.836,2.508,.026),steel)
detail((11.807,cy,.995),(.06,2.51,.154),steel)
for i in range(4):
    y=cy+(i-1.5)*.599
    detail((11.054,y,.482),(.063,.587,.688),rust if i==0 else trim)
    detail((11.019,y,.487),(.023,.537,.643),steel)
    for offset in (-.106,.106):
        stem((10.970,y+offset,.724),(11.014,y+offset,.724),.018,trim)
    stem((10.971,y-.115,.724),(10.971,y+.115,.724),.025,linen)

# A battered coffee urn with compression bands, drip tray, level tube,
# enamel gauge, tap and a pair of insulated carrying grips.
bx,by=11.462,-1.935
block((bx,by,1.394),(.46,.46,.936))
disc((bx,by,.964),.467,.076,black)
disc((bx,by,1.105),.38,.235,trim)
disc((bx,by,1.508),.459,.59,steel)
for z in (1.216,1.274,1.745,1.813):
    disc((bx,by,z),.483,.031,trim)
disc((bx,by,1.842),.435,.032,steel)
disc((bx,by,1.887),.11,.073,black)
for s in (-1,1):
    y=by+s*.282
    for d in (-.084,.084):
        stem((bx+d,by+s*.195,1.618),(bx+d,y,1.618),.027,trim)
    stem((bx-.098,y,1.618),(bx+.098,y,1.618),.052,black)
stem((bx-.202,by,1.274),(bx-.313,by,1.274),.054,trim)
stem((bx-.31,by,1.218),(bx-.31,by,1.325),.045,steel)
detail((bx-.33,by,1.329),(.103,.057,.032),rust)
detail((bx-.277,by,.949),(.237,.24,.046),trim)
for j in range(6):
    detail((bx-.302,by-.081+j*.032,.974),(.148,.011,.008),steel)
for z in (1.315,1.69):
    stem((bx-.183,by+.105,z),(bx-.241,by+.105,z),.031)
stem((bx-.232,by+.105,1.315),(bx-.232,by+.105,1.69),.024,linen)
stem((bx-.232,by+.105,1.315),(bx-.232,by+.105,1.43),.026,brass)
disc((bx-.226,by-.025,1.566),.146,.053,trim,True)
disc((bx-.255,by-.025,1.566),.115,.009,linen,True)
stem((bx-.262,by-.025,1.566),(bx-.262,by+.004,1.597),.01,rust)
prop('EnamelCup',(bx-.30,by,1.038),87)
# A shallow sink pan, exposed crook neck and the last clean plates.
detail((11.39,-1.127,.942),(.521,.626,.033),trim)
detail((11.39,-1.127,.955),(.462,.568,.012),black)
disc((11.484,-1.251,.963),.079,.004,steel)
for a,b in [((11.699,-1.127,.927),(11.699,-1.127,1.216)),
            ((11.699,-1.127,1.216),(11.62,-1.127,1.285)),
            ((11.62,-1.127,1.285),(11.461,-1.127,1.285)),
            ((11.461,-1.127,1.285),(11.461,-1.127,1.213))]:
    stem(a,b,.037,steel)
for y in (-1.262,-.992):
    disc((11.705,y,.972),.075,.096,steel)
    detail((11.705,y,1.025),(.125,.032,.024),trim)
for i in range(4):
    disc((11.38,-.394,.942+i*.031),.295,.029,linen)
    disc((11.38,-.394,.958+i*.031),.286,.004,trim)
disc((11.38,-.394,1.052),.265,.008,linen)
prop('Tin',(11.227,-.669,.998))

# The clock face reads 03:24 from the doorway. Local +Y is the right side
# of the face as seen by someone looking along +X.
y0,z0=-.262,2.47
disc((11.817,y0,z0),.741,.15,trim,True)
disc((11.73,y0,z0),.687,.036,rust,True)
disc((11.704,y0,z0),.617,.022,linen,True)
for j in range(12):
    a=radians(30*j)
    yy,zz=sin(a),cos(a)
    stem((11.685,y0+.24*yy,z0+.24*zz),(11.685,y0+.282*yy,z0+.282*zz),.024 if j%3==0 else .013,trim)
for a,l,m,w in [(102,.147,trim,.027),(144,.224,black,.014),(214,.252,rust,.008)]:
    stem((11.667,y0,z0),(11.667,y0+l*sin(radians(a)),z0+l*cos(radians(a))),w,m)
disc((11.642,y0,z0),.055,.046,trim,True)
# No additional shadow caster at the counter.
point((10.46,-1.69,2.04),(.85,.76,.53),1.36,3.54)

# A portable set, left on the ledge between the canteen and the timekeeper.
zone('02 Personnel/Last bus')
def printed_face(key,pos,w,h):
    face=actor(u.StaticMeshActor,'Last bus '+key,pos,90)
    face.set_actor_rotation(R(yaw=90,roll=90),False)
    face.set_actor_scale3d(V(w,h,1))
    setmesh(face.static_mesh_component,'/Engine/BasicShapes/Plane',
            '/Game/Kits/LastBus/M_'+key,False)


# The shift slip is clipped to the mesh partition, visible from the entrance.
sx,sy,sz=6.172,.849,1.592
detail((sx+.013,sy,sz),(.019,.333,.398),linen)
printed_face('Notice',(sx,sy,sz),.332,.3984)
mark('Farewell',(sx-.01,sy,sz),180)
for yy in (.69,1.007):
    stem((6.205,yy,1.095),(6.205,yy,2.426),.013)
for a,yy in ((-9,.74),(13,.954)):
    detail((sx-.004,yy,sz+.193),(.006,.091,.022),brass,a)
# Grille, analogue scale, paired knobs, carry handle, antenna and mains lead.
rx,ry,rz=6.174,2.055,1.271
for yy in (ry-.196,ry+.196):
    detail((rx,yy,1.11),(.162,.069,.05),black)
    stem((rx,yy,1.384),(rx,yy,1.495),.022)
stem((rx,ry-.199,1.495),(rx,ry+.199,1.495),.032,black)
detail((rx,ry,rz),(.204,.536,.278),rust)
detail((rx-.103,ry,rz),(.017,.499,.255),trim)
printed_face('Dial',(rx-.114,ry,rz),.48,.24)
for yy in (ry+.094,ry+.185):
    disc((rx-.129,yy,rz-.054),.057,.042,black,True)
    disc((rx-.152,yy,rz-.054),.046,.007,steel,True)
    detail((rx-.157,yy+.005,rz-.042),(.005,.004,.013),linen)
stem((rx+.048,ry-.201,1.391),(rx+.102,ry-.394,1.934),.01,steel)
for yy in (1.965,2.015,2.065):
    detail((rx-.051,yy,1.416),(.057,.039,.022),linen)
stem((rx+.087,ry+.15,1.205),(6.487,2.58,1.112),.012,trim)
stem((6.487,2.58,1.112),(6.465,3.391,1.123),.012,trim)
mark('Radio',(rx-.16,ry,rz),180)
box((rx-.119,ry+.152,rz+.031),(.009,.011,.021),tube,False,key='TuningLamp')
point((5.56,1.424,1.91),amber,.51,1.94)
