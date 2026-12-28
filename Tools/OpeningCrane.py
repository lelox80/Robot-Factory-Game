"""LS8 underslung travelling crane. Run with sub('Crane') after sub('Bay').

Metres. Gantry travels in X, Cab (including its hoist) in XY and Grab in XYZ.
The four Wire cylinders run from Grab underside + 1 m to Z 18 m. Their centres
bisect those heights and their Z scales are the difference, in metres.
"""

steel = 'M_Steel'
rubber = '/Game/Kits/Entry/M_Trim'
yellow = '/Game/Kits/Entry/M_Cable'
red_oxide = '/Game/Kits/Entry/M_Binder'
glass = '/Game/Kits/Entry/M_Rain'
patina = '/Game/Kits/Reclaim/M_Patina'
scale_rust = '/Game/Kits/Reclaim/M_Scale'
enamel = '/Game/Kits/Reclaim/M_Drab'
amber_lens = '/Game/Kits/Horizon/M_Sodium'
white_lens = '/Game/Kits/Horizon/M_Ice'
drum = '/Engine/BasicShapes/Cylinder'
cx, cy, deck = 204., 3.2, 15.
gy, foot, head = cy-4., 13.5, 18.
serial = dict(Gantry=0, Cab=0, Grab=0, Wire=0)


def moving(group, p, size, mat=None, *, model=cube, yaw=0, pitch=0,
           solid=False, shadow=True, key=None):
    if key is None:
        key = group + str(serial[group])
        serial[group] += 1
    part = mesh(model, p, yaw, size, solid, key, mat, pitch)
    if not shadow:
        part.static_mesh_component.set_cast_shadow(False)
    return part


def strut(group, start, end, width, thickness, mat, solid=False):
    dx, dy, dz = (b-a for a, b in zip(start, end))
    run = hypot(dx, dy)
    centre = tuple((a+b)*.5 for a, b in zip(start, end))
    moving(group, centre, (hypot(run, dz), width, thickness), mat,
           yaw=degrees(atan2(dy, dx)), pitch=degrees(atan2(dz, run)),
           solid=solid, shadow=mat != glass)


# The crane runways are fixed to the six pairs of roof stanchions. Only these
# parts are instanced. The red insulated power duct runs along the south side.
zone('08 High bay/Crane runways')
for side in (-1, 1):
    y = 8 + side*21.1
    for x in range(150, 216, 12):
        # Set the deep web back against the wall so a fully wound spreader
        # can reach S4 without sweeping through the underside of the runway.
        for offset, z, width, height, paint in ((.285, 17.47, .32, .12, patina),
                                                  (.285, 17.77, .14, .48, steel),
                                                  (.135, 18.04, .71, .10, patina),
                                                  (0., 18.125, .13, .07, rubber)):
            box((x, y+side*offset, z), (12, width, height), paint, False)
        box((x, y+side*.35, 17.32), (.73, .51, .18), scale_rust, False)
        box((x, y+side*.38, 16.91), (.34, .16, .91), steel, False,
            yaw=-90*side, pitch=-18)
        if side > 0:
            box((x, y-.34, 17.73), (12, .14, .21), red_oxide, False)
            box((x, y-.04, 17.66), (.14, .68, .08), rubber, False)
    for x in (144.57, 215.43):
        box((x, y, 18.39), (.54, .38, .60), scale_rust, False)
        box((x, y, 18.47), (.72, .29, .23), rubber, False)


# Two laced girders with a continuous running flange for the trolley wheels.
# End trucks ride on the wall rails. The upper ties clear the hoist machinery.
zone('08 High bay/Travelling bridge')
for side in (-1, 1):
    x = cx + side*1.82
    moving('Gantry', (x, 8, 18.47), (.98, 41.8, .14), patina)
    for y in (-7.675, 2.775, 13.225, 23.675):
        moving('Gantry', (x, y, 18.54), (10.45/12, 1.2, 1.17),
               model='Truss1200', yaw=90)
    moving('Gantry', (x, 8, 20.48), (.85, 41.8, .14), enamel)
    moving('Gantry', (x+side*.485, 8, 18.47), (.032, 41.76, .081), yellow)
    y = 8 + side*21.1
    moving('Gantry', (cx, y, 18.81), (5.66, .40, .79), enamel)
    moving('Gantry', (cx, y, 19.23), (5.72, .42, .12), scale_rust)
    for direction in (-1, 1):
        axle = cx + direction*2.35
        moving('Gantry', (axle, y, 18.47), (.62, .62, .32), rubber,
               model=drum, pitch=-90, yaw=90)
        moving('Gantry', (axle, y-side*.218, 18.47), (.31, .31, .094), patina,
               model=drum, pitch=-90, yaw=90)
        moving('Gantry', (cx+direction*2.78, y, 18.83), (.37, .31, .31), rubber,
               model=drum, pitch=-90)
    moving('Gantry', (cx, y-side*.205, 18.87), (1.1, .055, .23), yellow)
for y in (-12.68, -2.45, 8, 18.45, 28.68):
    moving('Gantry', (cx, y, 20.71), (4.39, .38, .32), patina)
moving('Gantry', (cx-2.09, 8, 19.02), (.45, 2.07, .58), model='UtilityRun', yaw=180)
for y in (2.9285, 13.0715):
    moving('Gantry', (cx-2.09, y, 19.46), (.16, .21, 2.01), scale_rust)
moving('Gantry', (cx+1.82, 28.72, 18.22), (.25, .20, .94), steel)
moving('Gantry', (cx+1.82, 28.70, 17.81), (1.25, .15, .12), yellow)


# Cab0 is a single load-bearing slab of laminated glass. Steel decking covers
# all but the viewing well, with no collision seams under the player's feet.
zone('08 High bay/Operator cab')
moving('Cab', (cx, cy, deck-.04), (3.2, 2.6, .08), glass, solid=True, shadow=False)
# Step the well around the toe of the pedestal so the right-hand lock remains
# visible where the driver's sightline crosses the joint with the windscreen.
for x, y, w, d in ((0, 4.02, 3.2, .96), (-1.24, 2.72, .72, 1.64),
                   (.92, 2.86, 1.36, 1.36), (.98, 2.04, 1.24, .28)):
    moving('Cab', (cx+x, y, deck-.038), (w, d, .08), steel)
moving('Cab', (cx-.88, 2.729, deck-.03), (.046, 1.658, .072), rubber)
moving('Cab', (cx+.24, 2.866, deck-.03), (.046, 1.384, .072), rubber)
moving('Cab', (cx-.32, 3.54, deck-.03), (1.13, .046, .072), rubber)
moving('Cab', (cx, 4.441, deck-.008), (2.66, .084, .023), yellow)
moving('Cab', (cx, 3.2, 17.75), (3.2, 2.6, .16), patina, solid=True)
moving('Cab', (cx, 4.409, 17.625), (3.16, .15, .12), enamel)
moving('Cab', (cx, 4.457, 17.622), (1.62, .079, .044), white_lens, shadow=False)
moving('Cab', (cx, 3.32, 17.49), (.77, .61, .75), model='StripLight')

# The lower windscreen slopes away from the floor opening. No horizontal
# mullion crosses the sightline to the raised spreader or the load underneath.
for x, width, thickness, paint in ((0, 2.93, .038, glass),
                                   (-1.483, .165, .093, patina),
                                   (1.483, .165, .093, patina)):
    strut('Cab', (cx+x, 2.18, 15), (cx+x, 1.951, 15.92),
          width, thickness, paint, solid=paint == glass)
    strut('Cab', (cx+x, 1.951, 15.92), (cx+x, 2.034, 17.69),
          width, thickness, paint, solid=paint == glass)
for x, w in ((-1.205, .66), (.9475, 1.175)):
    moving('Cab', (cx+x, 2.17, 15.02), (w, .084, .08), patina)
# A bracket from the port jamb carries the downward-facing work light.
moving('Cab', (cx-1.11, 1.99, 15.784), (.87, .097, .058), patina)
moving('Cab', (cx-.70, 1.99, 15.77), (.15, .15, .18), rubber,
       model=drum, yaw=90, pitch=-8)
moving('Cab', (cx-.70, 1.977, 15.68), (.128, .128, .013), 'M_Tube',
       model=drum, yaw=90, pitch=-8, shadow=False)
for side in (-1, 1):
    x = cx + side*1.486
    moving('Cab', (x, 3.21, 16.34), (.043, 2.44, 2.68), glass,
           solid=True, shadow=False)
    moving('Cab', (x, 3.31, 15.35), (.15, 2.28, .70), enamel)
    moving('Cab', (x+side*.073, 3.30, 15.04), (.32, .72, .148),
           model='RibPanel', yaw=0 if side > 0 else 180)
    moving('Cab', (x, 3.27, 15.722), (.205, 2.36, .067), patina)
    moving('Cab', (x, 3.81, 16.7), (.10, .061, 1.94), rubber)
    moving('Cab', (x, 4.377, 16.335), (.213, .216, 2.67), scale_rust)
    # Recessed grab irons face the arriving player, inside the door returns.
    for z in (15.74, 16.68):
        moving('Cab', (cx+side*1.42, 4.354, z), (.182, .075, .064), patina)
    moving('Cab', (cx+side*1.334, 4.354, 16.21), (.055, .055, .994), yellow,
           model=drum)
    moving('Cab', (x, 4.476, 16.87), (.085, .046, .32), amber_lens, shadow=False)

# Offset the working desk to starboard to keep a direct line through the floor.
# Runtime can place the mode text on the black face at (204.82,2.302,16.31),
# facing +Y. The two independent pilot lamps flank that face.
moving('Cab', (cx+.82, 2.55, deck), (.70, .54, .91), model='/Game/Kits/ShiftDesk/HoistDesk',
       yaw=90, solid=True, key='CabControl')
moving('Cab', (cx+.82, 2.233, 16.216), (1.128, .125, .44), patina)
moving('Cab', (cx+.82, 2.288, 16.31), (.807, .026, .157), '/Game/Kits/Entry/M_Display')
for x, key, lens in ((.346, 'CabAuto', amber_lens), (1.294, 'CabManual', 'M_Tube')):
    moving('Cab', (cx+x, 2.301, 16.31), (.122, .122, .044), rubber,
           model=drum, yaw=90, pitch=-90)
    moving('Cab', (cx+x, 2.324, 16.31), (.087, .087, .027), lens,
           model=drum, yaw=90, pitch=-90, key=key, shadow=False)
moving('Cab', (cx-1.42, 3.155, 15.028), (.39, .69, .50), model='Breaker')


# Suspended trolley. The wheel cheeks sit inboard of the running flanges,
# leaving the spreader free to approach the north end truck at S4.
zone('08 High bay/Hoist carriage')
for side in (-1, 1):
    x = cx + side*1.173
    moving('Cab', (x, 1.45, 18.11), (.296, 5.94, .396), enamel)
    for y in (-.86, 3.845):
        moving('Cab', (x, y, 18.526), (.205, .53, .70), scale_rust)
        moving('Cab', (cx+side*1.394, y, 18.734), (.388, .388, .125), rubber,
               model=drum, pitch=-90)
        moving('Cab', (cx+side*1.29, y, 18.734), (.193, .193, .329), patina,
               model=drum, pitch=-90)
    for y in (2.228, 4.037):
        moving('Cab', (x, y, 17.86), (.362, .31, .195), steel)
moving('Cab', (cx, -1.38, 18.294), (2.37, .20, .088), patina)
for y in (.073, 3.493):
    moving('Cab', (cx, y, 18.16), (2.37, .235, .282), patina)
moving('Cab', (cx, .92, 18.16), (1.88, 1.55, .82), enamel)
moving('Cab', (cx, 1.679, 17.824), (.55, .54, .45), model='Extractor', yaw=90)
moving('Cab', (cx, 1.05, 18.63), (1.74, .96, .13), scale_rust)
for side in (-1, 1):
    y = gy + side*.45
    moving('Cab', (cx, y, head), (.38, .38, 2.21), steel, model=drum, pitch=-90)
    for x in (-.997, -.788, .788, .997):
        moving('Cab', (cx+x, y, head), (.49, .49, .056), patina, model=drum, pitch=-90)


# Twin rotary locking heads with a witness stripe across each locking spindle.
# The two holes through the spreader remain open when seen from above.
zone('08 High bay/Spreader')
moving('Grab', (cx, gy, foot+.50), (3.20, .44, .36), enamel)
moving('Grab', (cx, gy, foot+.691), (3.18, .536, .092), scale_rust)
moving('Grab', (cx, gy+.22, foot+.502), (3.10, .034, .138), yellow)
for side in (-1, 1):
    x = cx + side*.94
    moving('Grab', (x, gy, foot+.724), (.32, 2.0, .292), patina)
    for fore in (-1, 1):
        y = gy + fore*.64
        moving('Grab', (x, y, foot+.92), (.194, .194, .16), steel, model=drum)
        moving('Wire', (x, y, (foot+1+head)*.5), (.048, .048, head-foot-1),
               rubber, model=drum, shadow=False)
        strut('Grab', (x, y, foot+.70), (cx+side*1.34, gy, foot+.39),
              .13, .16, scale_rust)
    lug = cx + side*1.326
    moving('Grab', (lug, gy, foot+.455), (.534, .534, .50), steel, model=drum)
    moving('Grab', (lug, gy, foot+.71), (.386, .386, .176), yellow, model=drum)
    moving('Grab', (lug, gy, foot+.804), (.105, .365, .025), rubber)
    moving('Grab', (lug, gy, foot+.189), (.224, .224, .23), rubber, model=drum)
    moving('Grab', (lug, gy, foot+.059), (.253, .548, .118), scale_rust)
    moving('Grab', (x, gy+.984, foot+.724), (.219, .032, .101), amber_lens, shadow=False)
