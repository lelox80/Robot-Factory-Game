"""Two attached service wings framing Gate 03. Metres, +X towards the works.
The west wall of the main building closes the east end of each wing.
"""
jacket = '/Game/Kits/Entry/M_Cable'


def trim(p, size, mat='M_Steel', yaw=0, pitch=0):
    box(p, size, mat, False, yaw, pitch=pitch)


def pipe(points, diameter=.14, mat='M_Steel'):
    for a,b in zip(points, points[1:]):
        x,y,z = (q-p for p,q in zip(a,b))
        run = hypot(x,y)
        mesh('/Engine/BasicShapes/Cylinder', tuple((p+q)*.5 for p,q in zip(a,b)),
             degrees(atan2(y,x)), (diameter,diameter,hypot(run,z)+.012),
             material=mat, pitch=degrees(atan2(z,run))-90)


def end_wing(x,y1,y2,top):
    # Three weather-facing walls, sealed cap and ground slab. The existing
    # asphalt continues under the slab and the main elevation is preserved.
    wall(x,y1,x,y2,0,top)
    wall(x,y1,-.08,y1,0,top)
    wall(x,y2,-.08,y2,0,top)
    floor(x,-.08,y1,y2,.09)
    floor(x-.14,.01,y1-.14,y2+.14,top+.19,'M_Steel')
    trim((x-.16,(y1+y2)/2,top+.12),(.15,y2-y1+.43,.33))
    for edge in (y1-.14,y2+.14):
        trim((x/2,edge,top+.12),(-x+.27,.14,.33))


def intake(x,y,z,angle,w,h):
    # The louvres project from the foundation and catch the edge of a lamp.
    nx,ny = cos(radians(angle)),sin(radians(angle))
    def p(depth,along,up):
        return x+nx*depth-ny*along,y+ny*depth+nx*along,z+up
    trim(p(.047,0,0),(.09,w,h),iron,angle)
    for i in range(7):
        trim(p(.135,0,h*(i-3)/7),(.184,w-.1,h*.07),'M_Steel',angle,-26)
    for d in (-.5,0,.5):
        trim(p(.146,w*d,0),(.16,.067,h+.08),'M_Steel',angle)


zone('01 Yard/Inbound dock')
# A complete loading spur behind the side bays, tied into the works.
end_wing(-13.5,-20.8,-11.92,8.36)
for x in (-13.46,-9.16,-4.86):
    mesh('Pier600',(x,-11.805,.04),90,(.62,.62,1.37))
    box((x,-11.796,1.12),(.69,.57,2.24))
    trim((x,-11.79,2.265),(.748,.61,.104),iron)
for i,x in enumerate((-11.31,-7.01,-2.71)):
    mesh('RibPanel',(x,-11.805,.32),90,(1,1.205,.82))
    trim((x,-11.765,.19),(3.69,.2,.34))
    trim((x,-11.735,3.636),(3.78,.27,.15),iron)
    mesh('UtilityRun',(x,-11.806,3.76),90,(.61,.621,.87))
    # Recessed clerestory with one weak light in the inboard bay.
    trim((x,-11.77,6.12),(3.74,.116,1.943),iron)
    for k in range(5):
        px=x+(k-2)*.718
        trim((px,-11.697,6.12),(.655,.061,1.743),
             tube if i==2 and k==3 else 'M_Steel')
    trim((x,-11.634,6.49),(3.66,.08,.066))
    trim((x,-11.634,5.169),(3.72,.229,.091))
    trim((x,-11.633,7.143),(3.81,.285,.121))
for z in (4.96,7.77):
    pipe([(-.18,-11.52,z),(-12.98,-11.52,z),(-13.44,-11.72,z),(-13.86,-12.17,z)],.158,iron)
for x in (-12.89,-8.53,-4.29,-1.23):
    for z in (4.96,7.77):
        trim((x,-11.635,z),(.105,.4,.21))
# A roof monitor above the inboard half breaks the 8 m parapet.
for x in (-8.54,-1.37):
    wall(x,-19.77,x,-13.82,8.55,2.65)
for y in (-19.77,-13.82):
    wall(-8.54,y,-1.37,y,8.55,2.65)
floor(-8.81,-1.1,-19.99,-13.6,11.38,'M_Steel')
for x in (-7.35,-4.96,-2.57):
    intake(x,-13.705,9.97,90,2.06,1.89)
for y in (-18.26,-15.31):
    mesh('Extractor',(-8.65,y,8.94),180,(1.25,1.28,1.15))
# Slatted receiving shutter in a deep jamb with a rain hood and buffer stops.
zone('01 Yard/Dock leveller')
for y in (-20.34,-12.47):
    mesh('Pier600',(-13.81,y,0),180,(.78,.78,1.34),True)
for y in (-19.524,-13.238):
    box((-13.785,y,3.31),(.35,.252,6.62))
    trim((-14,y,3.19),(.107,.111,6.38),iron)
# Torn guide and peeled slats. A bent bar lies below the point of leverage.
for i in range(4):
    z=1.236+i*.274
    trim((-13.695,-17.517,z),(.175,3.8,.257))
    trim((-13.708,-13.962,z),(.149,1.18,.249))
    trim((-14.039+i*.054,-15.08,z+.253-.048*i),(.88,.14,.196),iron,-115,14+i*4)
    trim((-14.035,-14.654,z+.133-.032*i),(.115,.72,.166),'M_Steel',-48,-13)
trim((-13.837,-14.98,1.68),(.099,.099,1.24),iron,0,-13)
pipe([(-14.67,-15.54,1.22),(-14.68,-15.46,1.12),(-14.36,-14.59,1.12),
      (-14.25,-14.48,1.22),(-14.2,-14.55,1.278)],.043,iron)
for i in range(6):
    trim((-14.18-.17*i,-14.93+sin(i)*.56,1.105),(.22,.047,.022),'M_Wall',73*i)
for i in range(4,18):
    trim((-13.691,-16.381,1.236+.274*i),(.175,6.08,.258),iron if i%4==0 else 'M_Steel')
trim((-13.927,-16.38,6.384),(.69,6.763,.573))
floor(-15.72,-13.56,-20.12,-12.6,1.086)
box((-14.64,-16.36,.452),(2.16,7.52,.902))
for y in (-18.73,-14.03):
    trim((-15.791,y,.636),(.174,.43,.789),iron)
    trim((-15.89,y,.917),(.055,.37,.09),jacket)
for i in range(5):
    trim((-15.48,-18.48+i*1.04,1.091),(.092,.676,.007),jacket)
for y in (-20.126,-12.594):
    rail(-15.63,y,-14.11,y,1.086)
    trim((-14.788,y,6.367),(2.58,.116,.147),iron)
    trim((-14.734,y,6.971),(2.27,.116,.117),pitch=30)
floor(-16.16,-13.48,-20.29,-12.43,6.628,'M_Steel')
lamp((-15.32,-16.29,6.173),cold,3.47,10,39,4,-68)
# Light skims across the wall, leaving the gate as the warm focal point.
trim((-8.03,-11.706,3.54),(.23,.693,.154))
lamp((-8.03,-11.553,3.226),cold,2.45,8.3,46,3,-54)
point((-5.46,-11.447,3.16),cold,.66,5.94)

# The gallery sits only 32 cm above this continuous roof, with no shaft
# behind its inner edge. The open return by the tower reaches the gallery.
zone('01 Yard/Air plant')
end_wing(-7.55,9.82,16.76,3.49)
rail(-7.57,9.84,-7.57,16.7,3.68)
rail(-7.57,9.84,-3.18,9.84,3.68)
for x in (-6.89,-4.58,-2.27):
    mesh('Extractor',(x,9.701,.78),-90,(1.13,1.16,1.21))
    trim((x,9.7,.549),(2.216,.314,.174))
    trim((x,9.7,2.897),(2.216,.32,.115))
for z in (.35,3.128):
    pipe([(-.18,9.423,z),(-7.044,9.423,z),(-7.62,9.49,z),(-7.89,9.93,z),
          (-7.89,16.47,z),(-7.73,16.99,z)],.142)
for y in (11.52,14.95):
    intake(-7.674,y,1.727,180,2.87,2.32)
for y in (10.01,13.23,16.48):
    trim((-7.758,y,1.748),(.253,.153,3.482))
    trim((-7.788,y,.3),(.355,.27,.54),iron)
# The fan motors are behind the tall return, beyond the last platform.
end_wing(-7.55,17.04,20.78,8.97)
for y in (17.34,20.38):
    mesh('Pier600',(-7.75,y,.013),180,(.46,.46,1.482),True)
for z in (.62,4.73):
    mesh('RibPanel',(-7.67,18.86,z),180,(1,.846,1))
mesh('UtilityRun',(-4.053,16.904,6.124),-90)
for x in (-6.33,-4.04,-1.77):
    intake(x,16.927,7.976,-90,1.982,1.18)
# Ducts carry exhaust back across the seam into the older wall.
for y,h in ((18.137,11.57),(19.69,12.88)):
    pipe([(-5.869,y,9.098),(-5.869,y,h-.662),(-5.251,y,h),(-.11,y,h)],.787)
    for x in (-4.776,-2.746,-.805):
        pipe([(x-.071,y,h),(x+.071,y,h)],.921,iron)
    for z in (9.312,10.05):
        pipe([(-5.869,y,z),(-5.869,y,z+.124)],.932,iron)
for x in (-6.81,-3.19):
    trim((x,16.731,5.21),(.136,.454,2.946))
point((-5.892,8.819,2.692),cold,.89,5.12)
point((-7.967,16.103,4.471),cold,.853,6.19)
