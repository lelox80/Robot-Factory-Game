"""Build the level-specific Weathered assets using the reusable Blender kit.

Use -- --output PATH to direct FBXs and the source scene to another folder.
The kit generator has no map, lighting, collision or gameplay responsibilities.
"""
import argparse
import math
from math import cos, pi, sin
from pathlib import Path
from random import Random
import sys

import bpy
from mathutils import Vector

KIT = Path(__file__).resolve().parents[1] / 'AssetKits' / 'Weathered'
sys.path.insert(0, str(KIT))
try:
    from kit_surface import MeshBuilder, export_fbx, preview_material
finally:
    sys.path.pop(0)


def build(out, *, portal_only=False):
    """Build the complete source scene in a fresh background session."""
    out = Path(out).resolve()
    out.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    random = Random(47)
    builder = MeshBuilder(seed=23601)
    face, panel = builder.face, builder.panel
    box, pipe, wire = builder.box, builder.pipe, builder.wire

    def finish(name):
        obj = builder.finish(name)
        if not portal_only or name == 'Portal':
            export_fbx(obj, out / (name + '.fbx'))

    def sign(x,y,z,w,h,t):
        face([(x,y+w/2,z-h/2),(x,y-w/2,z-h/2),(x,y-w/2,z+h/2),(x,y+w/2,z+h/2)],t,[(1,0),(0,0),(0,1),(1,1)])


    def bolt(x,y,z,r=2.2,side=-1):
        pipe((x,y,z),(x+side*1.1,y,z),r*1.38,3,8)
        pipe((x+side,y,z),(x+side*2.7,y,z),r,1,6)

    def moss(origin,along,width,depth,thickness):
        """Broken mat of damp moss hugging a ledge, with a few hanging tufts."""
        o = Vector(origin)
        u = Vector(along)
        v = Vector((u.y,-u.x,0))
        p = o
        q = o+v*depth
        r = q-Vector((0,0,thickness))
        count = max(4,int(width/8))
        for k in range(count):
            h = random.uniform(.45,2)
            drop = thickness*random.uniform(.32,1.7)
            a = o+u*((k+1)*width/count)+Vector((0,0,h))
            b = a+v*(depth+random.uniform(-.6,.8))
            c = b-Vector((0,0,drop))
            panel([p,q,b,a],22)
            panel([q,r,c,b],22)
            if random.random() < .26:
                face([r,c,(r+c)*.5-Vector((0,0,random.uniform(2,7)))],22)
            p,q,r = a,b,c

    # Bridge support and vertical utility pipes are part of the main portal mesh.
    for y in [-1550,1550]:
        box(1540,y,440,66,80,880,3)
        box(1540,y,125,71,85,167,7)
        for x in [490,1280]:wire([(x,y,0),(x,y,568),(x+120,y,661)],31,2)
    # Gate and yard wall
    for y in [-205,205]:
        box(0,y,158,66,62,316,63 if y<0 else 0,continuous=y<0)
        box(0,y,319,74,70,13,3)
        box(-35,y,76,6,43,130,7)
    box(0,0,310,40,370,23,3)
    box(-23,0,308,14,215,64,2)
    sign(-31,0,308,205,61,26)
    for y in [-260,-555]:
        box(-45,y,98,18,18,196,3)
        box(-45,y,8,49,49,16,1)
    box(-53,-260,140,36,51,74,2)
    box(-54,-260,181,54,65,8,3)
    box(-71.5,-260,156,1.6,36,26,6)
    for i in range(-4,5):box(-73,-260+i*3.6,156,2.1,1.8,25.8,1)
    sign(-72,-260,116,35,12,32)
    pipe((-71,-260,134),(-75,-260,134),9.2,3,12)
    pipe((-75,-260,134),(-76,-260,134),7.4,1,12)
    pipe((-76,-260,134),(-80,-260,134),5.7,3,12)
    wire([(-60,-260,110),(-60,-260,81),(-60,-263,72),(-60,-270,65),(-60,-281,62),
          (-60,-533,62),(-60,-544,65),(-60,-552,72),(-60,-555,82),(-60,-555,102)],4.7,38)
    for y in (-325,-421,-501):
        pipe((-60,y-2,62),(-60,y+2,62),5.5,3)
    for y in (-260,-555):
        pipe((-60,y,90),(-60,y,98),6.5,3)
        pipe((-60,y,87),(-60,y,91),5.7,1)
    box(-54,-555,140,37,77,91,3)
    box(-73,-555,141,3,61,73,1)
    sign(-75,-555,165,55,18,28)
    for y in [-574,-555,-536]:box(-78,y,132,7,14,36,6)
    for y in [-574,-536]:box(-84,y,143,10,12,8,5)

    for y in (-205,205):
        box(0,y,336,43,43,18,3)

    box(-45,205,220,16,79,99,3)
    sign(-54,205,220,73,94,25)
    wire([(0,205,316),(0,205,410),(-72,205,410),(-72,205,385)],6,3)


    for y in (-205,205):
        # Open guards. Existing emissive cubes at Z 352 remain exposed.
        box(0,y,365,31,31,3,3)
        for sx in (-14,14):
            for sy in (-14,14):box(sx,y+sy,353,2,2,25,3)
        for z in (345,360):
            for sy in (-14,14):box(0,y+sy,z,30,1.5,1.5,1)
        for side in (-1,1):
            for z in (23,129,296):
                bolt(-38 if z<134 else -33,y+side*17,z)
        box(0,y,6,69,65,11,3)
        moss((-27,y-33,325.5),(0,1,0),65,-10.9,5)
        moss((36,y-29,325.5),(0,1,0),58,-8,3)
    for cy in (-238,-282):
        for cz in (108,173):bolt(-71,cy,cz,1.3)
    for cy in (-106,106):
        for cz in (282,334):bolt(-30,cy,cz,2)
    for cy in (-577,-533):bolt(-74.5,cy,110,1.1)
    finish('Portal')

    # The sliding panel keeps its existing 356 cm width, 377 cm stroke and origin.
    # Each seam is an actual folded sheet. Adjacent facets share continuous UVs.
    for i in range(20):
        y=-170+i*17
        fold=[(2.6,y),(-2.2,y+2.6),(-2.2,y+14.4),(2.6,y+17)]
        for (x,a),(xx,b) in zip(fold,fold[1:]):
            ua=(a+170)/340
            ub=(b+170)/340
            face([(x,a,20),(xx,b,20),(xx,b,260),(x,a,260)],63,
                 [(ua,0),(ub,0),(ub,1),(ua,1)])
    for z in (20,85,260):
        box(0,0,z,13,356,15,3)
        box(-6.9,0,z+4,1.3,355,1.7,1)
        for y in range(-153,154,51):bolt(-6.5,y,z,1.8)
    for y in (-86,86):
        pipe((-5,y-78,92),(-5,y+78,253),5,3,4)
        for sy,sz in ((-72,99),(72,246)):bolt(-9,y+sy,sz)
    for y in (-165,165):box(-8,y,145,5,14,252,7)
    finish('Gate')

    # Fencing
    box(0,0,15,16,300,30,2)
    for z in [39,212,231]:box(0,0,z,7,300,6,3)
    box(0,147,122,10,10,244,1)
    for j in range(-320,321,32):
        for side in (-1,1):
            a,b=max(-150,j-86),min(150,j+86)
            if b>a:pipe((0,a,125+side*(a-j)),(0,b,125+side*(b-j)),.86,3,3)

    for a,b in [(-149,-45),(-29,46),(67,146)]:
        moss((-9,a,30),(0,1,0),b-a,18,6)
        moss((8.5,b,30.2),(0,-1,0),b-a,17,5)
    for y in (-119,77):
        for i in range(9):
            x0=random.choice([-1,1])*12
            y0=y+random.uniform(-7,7)
            t=(x0+random.uniform(-7,7),y0+random.uniform(-9,9),random.uniform(9,24))
            face([(x0-1.6,y0,.4),(x0+1.6,y0+1,.4),t],random.choice([22,21,13]))
    finish('Fence')

    for y,r in [(-110,38),(0,53),(100,29)]:
        pipe((-800,y,0),(800,y,0),r,4 if y==-110 else 1)
        for x in range(-790,800,400):pipe((x,y,0),(x+18,y,0),r+9,3)
    for y in (-174,174):
        for z in (-75,106):box(0,y,z,1600,12,16,3)
        for i in range(8):
            pipe((-800+200*i,y,-75),(-600+200*i,y,106),8,2,4)
            box(-800+200*i,y,13,12,12,182,2)
    for x in [-750,750]:box(x,0,-85,53,387,38,3)

    for y in (-174,174):
        for k in (-700,-394,-211,25,380,634):
            moss((k,y+8,-67),(1,0,0),random.uniform(63,141),16,12)
    finish('Bridge')

    # A painted metal pedestrian leaf, using the existing moving door's pivot.
    box(0,0,121,12,141,242,63)
    box(-6,0,166,3,105,79,3)
    sign(-8,0,166,93,67,10)
    for z in (129,203):
        for y in (-48,48):bolt(-7.5,y,z,1.45)
    box(-6.6,0,20,2,134,30,1)
    box(-8,51,106,5,12,36,3)
    for z in (93,119):bolt(-10,51,z,1.3)
    pipe((-9,51,106),(-19,51,106),4,1)
    pipe((-18,51,106),(-18,26,106),3.7,62)
    finish('StaffDoor')

    # Continuous shell, enough clearance for the sliding door and adjoining line.
    for s in [-1,1]:
        box(2115,s*557,192,30,972,384,0)
        box(2730,s*1030,192,1270,30,384,44)
        box(2730,s*1011,74,1210,9,148,48)
        for y in [209,609,910]:
            box(2092,s*y,201,16,221,115,3)
            sign(2082,s*y,201,209,104,40 if y==609 and s<0 else 10)
            box(2086,s*y,139,49,239,10,1)
            box(2131,s*y,199,4,217,115,10)
        for y in [410,821]:
            pipe((2020,s*y,0),(2020,s*y,520),18,4)
            for z in [70,320,480]:box(2050,s*y,z,98,52,15,3)

        box(2060,s*72,125,94,14,250,3)
        box(1910,s*309,148,18,18,296,4)
        pipe((1930,304*s,0),(1930,304*s,106),9,15)
        for z in [15,150,327]:box(2730,1001*s,z,1230,14,10,4)
        for y in [285,320,851]:
            pipe((2130,s*y,313),(3324,s*y,313),10,1 if y!=320 else 4)
        for x in [2200,2530,2890,3250]:
            box(x,s*530,337,21,941,28,3)
            box(x,s*302,312,8,75,37,2)
    box(2115,0,318,30,148,140,0)
    box(2020,0,305,282,691,28,2)
    box(1876,0,308,14,691,27,4)
    box(3345,0,180,26,2050,360,0)
    box(3320,0,127,21,165,254,63)
    for y in [-90,90]:box(3308,y,130,25,16,260,3)
    box(3308,0,261,25,196,16,3)
    box(3308,0,191,4,103,63,3)
    sign(3305,0,191,99,59,31)
    box(3306,51,111,8,15,37,3)
    for z in (98,124):bolt(3302,51,z,1.6)
    pipe((3302,51,111),(3287,51,111),5,1,8)
    pipe((3288,51,111),(3288,21,111),3.7,62,7)
    for z in (54,189):
        box(3302,-77,z,8,12,31,3)
        pipe((3295,-81,z-17),(3295,-81,z+17),4,1,8)
        for dz in (-11,11):bolt(3298,-73,z+dz,1.5)
    for y in (-83,83):
        for z in (14,230):bolt(3295,y,z,2.2)
    box(3308,0,5,4,158,9,3)
    # Local wall banding above the lockers.
    for side in (-1,1):
        for y in range(130,1000,158):
            box(3330,y*side,283,7,5,153,2)
            bolt(3326.5,y*side,289,1.9)
    box(3327,0,334,14,2051,8,3)
    box(2730,0,366,1264,2100,22,3)
    box(2730,0,439,1264,2080,120,48)
    box(2080,0,392,46,2120,27,4)
    box(2084,0,502,73,2130,20,3)
    box(2730,0,-6,1212,2028,14,41)
    box(2060,0,265,54,212,41,3)
    sign(2031,0,265,200,39,29)
    sign(2097,-618,84,106,82,37)
    for x,y in [(2290,0),(3010,0),(2500,-610),(2940,603)]:
        box(x,y,326,46,193,14,3)
    finish('Staff')

    for x in [-97,0,97]:
        box(x,0,53,6,6,106,33)
        box(x,0,8,10,10,15,3)
    for z in [48,103]:
        pipe((-100,0,z),(100,0,z),4,33,6)
    box(0,0,10,200,6,16,3)

    for x in [-97,0,97]:
        for z in (48,103):
            pipe((x-3,0,z),(x+3,0,z),5,3,8)
    finish('Rail200')

    # Enclosed access gallery, compatible with Deck200 and Rail200.
    for side in [-1,1]:
        box(0,side*112,160,200,16,362,0)
        box(0,side*102,62,200,6,136,2)
        for z in (14,135,282):
            box(0,side*99,z,200,8,8,3)
        for x in [-96,96]:
            box(x,side*100,161,8,9,320,1)
        for j in range(3):
            pipe((-100,side*90,226+14*j),(100,side*90,226+14*j),5,4 if j==0 else 1)
        box(0,side*90,241,10,19,48,3)
    box(0,0,313,200,226,18,3)
    box(-94,0,299,12,205,20,1)
    for y in [-75,-46,61]:
        pipe((-100,y,285),(100,y,285),11,1)
    finish('Gantry200')
    box(0,0,155,25,244,354,0)
    box(-18,0,132,18,164,264,3)
    box(-32,0,124,11,148,248,63)
    sign(-39,0,170,102,57,10)
    box(-41,58,106,7,12,32,3)
    pipe((-44,58,106),(-51,58,106),4,1,8)
    pipe((-51,58,106),(-51,32,106),3,62,8)
    box(-40,0,35,6,139,56,1)

    for z in (41,195):
        box(-41,-69,z,8,12,34,3)
        pipe((-45,-70,z-15),(-45,-70,z+15),4,4)
        for dz in (-11,11):bolt(-45,-65,z+dz,1.35)
    finish('GantryEnd')

    # Press tooling. Local Z zero on the ram is the face of the die.
    for y in [-123,123]:
        box(0,y,289,124,51,578,62)
        box(0,y,51,143,69,102,3)
        box(0,y,165,128,54,94,7)
        for x in [-58,58]:
            pipe((x,y*.79,123),(x,y*.79,510),10,1,10)
        wire([(43,y,535),(43,y,610),(-85,y,610),(-85,y,373),(-63,y,323)],8,4)
        for h in range(260,441,54):box(-64,y,h,8,38,12,3)
    box(0,0,530,178,327,131,4)
    box(0,0,465,192,336,22,3)
    box(0,0,598,181,327,12,1)
    box(-92,0,529,9,167,82,3)
    sign(-98,0,529,80,74,49)
    for y in [-98,98]:
        for h in [497,559]:pipe((-90,y,h),(-99,y,h),7,1,6)
    pipe((0,0,447),(0,0,485),56,3,14)
    for y in [-95,95]:
        pipe((0,y,590),(0,y,706),29,1,12)
        pipe((0,y,681),(0,y,695),36,4,12)

    for y in (-123,123):
        for z in (198,327,401):
            box(-64,y,z,6,54,10,3)
            for sy in (y-16,y+16):bolt(-67,sy,z,3.8)
        for z in (261,366,423):
            pipe((8,y, z),(8,y+math.copysign(32,y),z),13,3,8)
            pipe((8,y+math.copysign(32,y),z),(8,y+math.copysign(36,y),z),8,1,6)
        for sy in (-19,19):
            for z in (488,577):bolt(-89,y+sy,z,4)
        box(0,y,573,183,6,8,3)
    finish('StampFrame')

    for side in [-1,1]:
        y=side*92
        box(0,y,114,300,12,55,2)
        box(0,y,147,300,13,12,1)
        box(0,y,65,300,9,11,3)
        for x in [-115,115]:
            box(x,y,60,18,18,120,1)
            box(x,y,7,39,39,14,3)
            pipe((x,y,112),(x,side*106,112),18,3,12)
            pipe((x,y,112),(x,side*109,112),8,4)
    box(0,0,123,300,180,31,3)

    for side in (-1,1):
        for x in (-142,-67,0,67,142):
            box(x,side*97,115,8,5,46,3)
            for z in (99,129):
                pipe((x,side*99,z),(x,side*102,z),2.75,1,6)
    finish('TrackBase300')

    # Lettering and mounting frame sit ahead of the four original vertical risers.
    for y in [-420,-280,280,420]:
        # Split the riser at its visible collars so each rain streak begins
        # directly beneath a real joint. Adjacent spans have identical radii.
        breaks=[511,*range(540,2980,268),2980]
        for z,bottom in zip(breaks[1:],breaks):
            pipe((0,y,bottom),(0,y,z),38,1)
        for z in range(540,2980,268):pipe((0,y,z),(0,y,z+17),48,3)
    for z in [543,1670,2730]:box(0,0,z,133,1000,38,3)
    # The mounting collars extend to x=-48. Keep all lettering on the near side.
    box(-60,0,2150,18,800,860,3)
    for sy in (-1,1):
        y=sy*392
        box(-72,y,2150,10,16,864,1)
        for z in (1755,2150,2545):bolt(-77,y,z,4.2)
    for z in (1727,2573):
        box(-72,0,z,10,792,14,1)
        for y in (-359,-190,0,190,359):bolt(-77,y,z,3.8)
    for y in (-235,235):
        box(-91,y,2585,181,29,25,3)
        box(-175,y,2567,48,120,31,3)

    sign(-70,0,2150,768,826,24)
    for z in (605,1400):
        for y in [-180,0,180]:sign(-37,y,z,165,155,10)

    finish('Crown')

    # Oil-stained concrete and non-emissive yellow lane markings.
    box(0,0,-13,600,600,26,30)
    for y in (-281,281):
        box(0,y,1,600,9,2,11)
    for x in (-278,278):
        box(x,0,1,11,571,2,15)

    finish('Slab600')

    # Smaller press models share the production press finish and body details.
    for s in (-1,1):
        box(0,s*114,236,108,44,472,62)
        box(0,s*114,82,117,49,121,7)
        box(0,s*114,19,142,68,38,3)
    box(0,0,448,163,315,120,4)
    box(-83,0,451,6,104,101,3)
    sign(-87,0,451,87,94,49)
    pipe((0,0,396),(0,0,266),43,1,12)
    box(0,0,249,153,180,38,4)
    box(0,0,227,141,168,12,3)
    for s in (-1,1):
        wire([(7,127*s,470),(7,127*s,551),(2,49*s,590),(2,49*s,641)],14,3)

    for side in (-1,1):
        sy=side*114
        box(0,sy,364,113,49,11,3)
        box(0,sy,157,113,49,11,3)
        for z in (157,364):
            for dx in (-38,38):
                pipe((dx,sy+22*side,z),(dx,sy+29*side,z),4,1,6)
        for yy in (sy-15,sy+15):
            for z in (157,364):bolt(-56.5,yy,z,3)
        for yy in (side*82,side*129):
            for z in (415,478):bolt(-81.5,yy,z,4.5)
        for dx in (-49,49):
            pipe((dx,sy,150),(dx,sy,382),8,1,8)
        box(0,sy,382,141,59,19,3)
        wire([(43,sy,492),(48,sy,529),(-62,sy,529),(-65,sy,364),(-55,sy,331)],6,3)
        for z in (242,338):
            pipe((0,sy,z),(0,side*144,z),13,3,8)
            pipe((0,side*144,z),(0,side*149,z),8,1,6)
    box(0,0,393,167,316,12,3)
    box(0,0,500,164,317,12,1)
    for z in (283,332,359):
        pipe((0,0,z),(0,0,z+7),46,3,12)
    box(-77,0,249,3,142,24,7)
    finish('Press')

    for y in (-69,69):
        box(0,y,111,300,14,38,2)
        box(0,y,132,300,16,6,62)
        for x in (-126,126):
            box(x,y,54,10,10,108,3)
            box(x,y,6,28,25,11,1)
    for x in range(-140,141,20):
        pipe((x,-62,114),(x,62,114),9,1,9)
    box(0,0,96,298,128,10,3)

    for s in (-1,1):
        for x in (-125,-63,0,63,125):
            box(x,s*77,111,8,6,35,3)
            for z in (102,121):
                pipe((x,s*79,z),(x,s*82,z),2.6,1,6)
    finish('Roller300')

    # Repeatable 10 m facade bay with clerestories, recessed glazing and ribbed cladding.
    box(95,0,1310,166,1000,2620,3)
    for z in [200,595,1020,1460,1900,2340]:
        for y in [-375,-125,125,375]:
            box(8,y,z,16,249,425,42 if z<800 else 9)
    for z in (645,1440,2330):
        box(-18,0,z,46,984,177,3)
        for y in range(-400,401,200):sign(-42,y,z,192,154,40 if (y+z)%3==0 else 10)
        box(-35,0,z+92,74,1000,15,4)
    for y in [-478,478]:box(-18,y,1310,62,43,2620,1)
    for z in [54,460,841,1730,2610]:box(-26,0,z,63,1000,31,2 if z<500 else 3)
    for y in (-432,412):
        pipe((-64,y,0),(-64,y,2670),14,1)
        for z in range(125,2610,335):box(-55,y,z,57,38,12,3)
    for i in [-304,-103,102,302]:
        box(-46,i,1450,19,10,186,3)
    for y in [-412,452]:
        wire([(-55,y,2350),(-75,y+43,1880),(-60,y,1460)],3,6)
    finish('Bay')

    box(0,0,1050,1820,1000,2100,48)
    finish('Shell')

    for z in range(0,6500,500):
        pipe((0,0,z),(0,0,z+500),178-z*.009,4 if z>=4700 and z%1000==0 else 0,14,174-z*.009)
        pipe((0,0,z),(0,0,z+16),188-z*.009,3,14)
    for z in [4200,5800,6480]:
        pipe((0,0,z),(0,0,z+23),221,3,14)
        for a in range(12):
            p=(201*cos(a*pi/6),201*sin(a*pi/6))
            pipe((*p,z),(*p,z+105),6,4,5)
        pipe((0,0,z+98),(0,0,z+108),207,4,14)
    finish('Stack')

    # Utility towers, pipe runs, monumental wordmark
    for z in (0,440,880,1320,1760,2200,2640,3080):
        box(0,0,z+200,560,610,440,9)
        box(0,0,z+418,630,678,28,3)
        for y in (-302,302):
            box(-293,y,z+200,40,40,440,4)
        for y in [-184,0,184]:box(-290,y,z+200,28,146,224,12)
    for y in [-245,249]:pipe((-354,y,0),(-354,y,3760),42,2)
    box(0,0,3530,658,711,84,3)
    finish('Tower')

    for y in [-2310,3190]:
        for z in range(0,3700,320):
            pipe((1720,y,z),(1720,y,z+320),164,1,16)
            pipe((1720,y,z),(1720,y,z+18),173,3,16)
        pipe((1720,y,3840),(1720,y,3980),164,4,16,27)
        wire([(1720,y,3930),(1720,y,4270),(2690,y,4270),(2690,y,3810)],27,2)
    finish('Cyclones')

    # Deep roof overhangs, roof monitors and fractured panes.
    for i in range(-4,5):
        x=2490 if abs(i)>1 else 2470
        z=2620 if abs(i)>1 else 3130
        y=i*1000
        box(2990,y,z,1210,999,44,3)
        box(2630,y,z+133,86,999,236,48)
        for j in range(-400,401,200):sign(2584,y+j,z+136,188,183,10 if j%3 else 40)
        for dy in [-493,0,493]:
            pipe((2580,y+dy,z+268),(3540,y+dy,z+40),16,3,4)
        for j in range(5):
            h=z+264-j*46
            box(2678+192*j,y,h,201,998,48,1)
    for s in (-1,1):
        box(2560,s*1274,256,280,465,512,42)
        box(2350,s*1720,240,356,681,480,48)
        box(2168,s*1710,226,14,476,440,11)
        for y in [1450,1970]:box(2148,s*y,237,45,33,474,7)
        box(2230,s*1710,498,465,690,46,3)
        sign(2139,s*1710,368,122,142,49 if s==-1 else 57)
        for y in ([1210,1440,1694,1920] if s>0 else [1210,1440,1694]):
            pipe((2364,y*s,520),(2364,y*s,2260),26 if y<1500 else 39,1)
    box(2590,0,1670,312,1000,2330,48)
    # Service galleries, ladders and exposed switchbacks.
    def gallery(x,y,z,length):
        box(x,y,z,182,length,21,3)
        for h in (47,103):box(x-85,y,z+h,8,length,7,4)
        for i in range(int(length/140)+1):
            a=y-length/2+i*140
            box(x-85,a,z+51,7,7,104,4)
            pipe((x-73,a,z-6),(x+89,a,z-126),7,1,4)
    for h in (1768,):gallery(2260,-1650,h,2240)
    gallery(2250,1310,1260,1400)
    for i in range(2,5):
        z=530+i*350
        a,b=(-1760,-1180) if i%2 else (-1180,-1760)
        for j in range(17):
            box(1990,a+(b-a)*j/17,z+j*350/17,142,36,13,1)
        for x in [1922,2058]:
            for h in [-18,96]:pipe((x,a,z+h),(x,b,z+h+350),7,4 if h>0 else 3,5)
            for j in range(5):
                box(x,a+(b-a)*j/4,z+350*j/4+46,6,6,108,4)
        box(2010,b,z+350,201,174,18,3)
    for y in (-1810,-1130):box(2080,y,1120,23,26,2240,3)
    for s in [-1,1]:
        for i in range(3):
            wire([(2190,1110*s,1630+i*41),(2130,510*s,1270+i*33),(2190,303*s,1260+i*40)],5,6)
    # Weathered vertical production numbers on the higher wing.
    box(2060,1460,2080,73,650,1140,48)
    sign(2021,1460,2070,610,881,49)
    for z in (1510,2660):box(2016,1460,z,132,697,38,3)
    finish('ServiceFacade')
    # Cutout for the bridge inside the original ten metre facade bay.
    box(70,0,360,144,1000,720,42)
    box(70,0,1830,144,1000,1580,9)
    for y,width in [(-280,440),(340,320)]:
        box(70,y,880,144,width,320,48)
    for z in [645,1440,2330]:
        box(-18,0,z,46,984,177,3)
        for y in range(-400,401,200):
            sign(-42,y,z,192,154,40 if y==0 else 10)
        box(-35,0,z+92,74,1000,15,4)
    for y in (-480,480):
        box(-18,y,1310,62,43,2620,1)
    for y in (-62,182):
        box(-34,y,888,55,18,308,7)
    box(-42,60,1045,77,280,29,4)
    for z in (55,459,1730,2610):
        box(-26,0,z,63,1000,31,3)
    finish('BayHatch')

    box(0,0,300,30,600,600,48)
    for y in (-291,0,291):
        box(0,y,300,58,18,600,3)
    for z in (40,490,591):
        box(0,0,z,44,600,17,1)
    for s in [-1,1]:
        pipe((s*29,-300,154),(s*29,300,154),9,4)
    finish('Wall600')
    box(0,0,300,55,55,600,1)
    box(0,0,68,61,61,136,7)
    for z in range(0,590,137):
        box(0,0,z,76,76,12,3)
    for s in [-1,1]:
        pipe((39,31*s,0),(39,31*s,600),8,4)
    finish('Column600')

    for y in [-75,0,75]:
        pipe((-300,y,0),(300,y,0),27,4 if y==0 else 1,10)
        for x in (-248,248):
            pipe((x,y,0),(x+18,y,0),33,3,10)
    for x in (-220,220):
        box(x,0,-37,23,234,16,3)
        for s in [-1,1]:
            box(x,s*112,95,11,11,267,3)
    finish('Manifold600')

    # Steam line across the drop, 600 cm centres.
    pipe((0,-300,0),(0,300,0),41,1,16)
    for y in [-245,-112,96,235]:
        pipe((0,y-6,0),(0,y+6,0),49,3,16)
        pipe((0,y-2,0),(0,y+2,0),50,4,16)
        for k in range(10):
            angle=k*pi/5
            x,z=45*cos(angle),45*sin(angle)
            pipe((x,y-9,z),(x,y+9,z),3,1,5)
    for y in [-165,178]:
        pipe((0,y-7,0),(0,y+7,0),42,15,16)
        box(0,y,-48,107,14,14,3)
        for side in (-1,1):box(51*side,y,157,6,6,420,1)
    finish('Riser600')

    print('UV conflicts resolved',builder.rows_replaced)
    mat = preview_material(KIT / 'T_Chalk.png')
    for j, obj in enumerate(bpy.context.collection.objects):
        obj.data.materials.append(mat)
        if obj.name == 'Bridge':
            obj.location = (0, 1500, 130)
        elif obj.name not in ('Portal', 'Gate', 'Staff', 'Crown'):
            obj.location = (1100 + (j % 3)*620, (j//3)*820, 0)
        elif obj.name == 'Crown':
            obj.location = (2340, 0, -55)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(out / 'Weathered.blend'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=KIT)
    parser.add_argument('--portal-only', action='store_true')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    build(args.output, portal_only=args.portal_only)
