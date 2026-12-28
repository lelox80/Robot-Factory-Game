"""LS8 and its S4 landing, in metres. Executed by the opening map builder.
The connector at x144 belongs to Dispatch. S4 can be extended north at y-20.
"""

patina = '/Game/Kits/Reclaim/M_Patina'
scale_rust = '/Game/Kits/Reclaim/M_Scale'
enamel = '/Game/Kits/Reclaim/M_Drab'


def rack_plate(code, p, yaw):
    # Stock codes sit on the end frames, not in the air between aisles.
    x, y, z = p
    x, y = x-.58*sin(radians(yaw)), y+.58*cos(radians(yaw))
    box((x-.036*cos(radians(yaw)), y-.036*sin(radians(yaw)), z),
        (.065, .79, .29), enamel, False, yaw=yaw)
    sign(code, (x, y, z), yaw=yaw, size=.17, color=(.68, .59, .42))


# The crane runs below the roof steel. Its rails belong to OpeningCrane.
zone('08 High bay/Envelope')
floor(144, 216, -14, 30, 0)
floor(144, 216, -14, 30, 24.24, mat='M_Steel')
wall(144, -14, 164.9, -14, 0, 24)
wall(168.1, -14, 216, -14, 0, 24)
wall(164.9, -14, 168.1, -14, 4.8, 19.2)
wall(216, -14, 216, 30, 0, 24)
wall(144, 30, 216, 30, 0, 24)

zone('08 High bay/Roof lattice')
for _bx in range(150, 216, 12):
    for _by in (-13.61, 29.61):
        for _bz in range(0, 24, 6):
            mesh('Pier600', (_bx, _by, _bz), scale=(.57, .57, 1))
    for _by in (-8.5, 2.5, 13.5, 24.5):
        mesh('Truss1200', (_bx, _by, 22.35), yaw=90, scale=(11/12, 1, 1))
    for _by in (-12.9, -10.45, 4.4, 19.5):
        box((_bx, _by, 22.04), (12, .29, .62), solid=False)
for _by in (-9.8, -3.8, 2.2, 8.2, 14.2, 20.2, 26.2):
    mesh('UtilityRun', (215.84, _by, 10.1), yaw=180)
    mesh('Extractor', (215.84, _by, 16.4), yaw=180, scale=(1, 1.8, 1.8))

# First view along the empty loading lane. Step away from the parapet to descend.
zone('08 High bay/Observation deck')
floor(144, 150, -1.6, 12, 6, mat='M_Steel')
rail(144.14, -1.52, 149.93, -1.52, 6)
rail(149.93, -1.52, 149.93, 9.3, 6)
rail(149.93, 11.7, 149.93, 11.94, 6)
rail(144.14, 11.94, 146.60, 11.94, 6)
rail(149, 11.94, 149.93, 11.94, 6)
for _bx in (144.85, 149.58):
    for _by in (-1.04, 8.79, 11.5):
        mesh('Pier600', (_bx, _by, 0), scale=(.54, .54, .96), solid=True)
stairs(162, 150, 10.5, 2.4, 0, 6)
mark('Start7', (148.6, 3, 6), yaw=0)
mark('Blackout', (162.4, 10.5, 0))
mesh('Breaker', (144.13, 7.3, 6.62))
mesh('Trolley', (145.15, -.64, 6), yaw=90, solid=True)
sign('LS8', (144.24, 8.75, 8.72), yaw=0, size=.9, color=cold)
sign('PICKING', (144.24, 8.75, 8.05), yaw=0, size=.28, color=amber)
sign('08', (150.09, 3, 4.62), yaw=0, size=.85, color=amber)
box((149.88, 3, 4.62), (.36, 3.2, 1.6), solid=False)
point((146.7, 4.6, 8.1), color=cold, power=.30, radius=4.5)

# Caged flood on the inspection deck catches the freight ribs on the way up.
box((149.96, 1.64, 5.57), (.28, 1.44, .47), scale_rust, False)
box((150.12, 1.64, 5.57), (.08, 1.22, .30), '/Game/Kits/Horizon/M_Sodium', False)
for _y in (1.09, 1.36, 1.64, 1.92, 2.19):
    box((150.175, _y, 5.57), (.045, .032, .37), patina, False)
_flood = actor(u.SpotLight, 'Intake flood', (150.22, 1.64, 5.57), -10, -8, ['Grid']).light_component
_flood.set_mobility(u.ComponentMobility.MOVABLE)
_flood.set_editor_properties(dict(use_inverse_squared_falloff=False, attenuation_radius=1720.,
                                 source_radius=12., light_falloff_exponent=2.2, inner_cone_angle=13.,
                                 outer_cone_angle=29., volumetric_scattering_intensity=.16))
_flood.set_cast_shadows(True)
_flood.set_light_color(C(1., .62, .35, 1.))
_flood.set_intensity(10.)

# Each maintenance run replaces the plinths of two adjoining bays.
# Raise their actual UBX bases but keep the crowns at the same height.
_runs = ((163, 18, 1, 0), (170, 10, 1, 0), (178, 14, 1, 0), (174, -3.5, 0, -1))
_raised = {(x+dx*t, y+dy*t) for x, y, dx, dy in _runs for t in (-2, 2)}


def stock_rack(x, y, yaw, scale):
    base = 1.20 if (x, y) in _raised else 0
    mesh('Rack1500', (x, y, base), yaw=yaw, scale=(1, 1, scale-base/15), solid=True)


# The cross aisle between returns and dispatch leads to the S4 gate.
# Different pallet count and orientation between the intake and dispatch banks.
zone('08 High bay/A - Returns')
for _bi, _bx in enumerate((146, 150, 154, 158)):
    mesh('Rack1500', (_bx, -11.25, 0), yaw=180*(_bi % 2),
         scale=(1, 1, (.83, .77, .70, .81)[_bi]), solid=True)
    rack_plate('A%02d' % (_bi+1), (_bx, -9.20, 3.2), 90)
zone('08 High bay/B - Cross picking')
for _bi, _bx in enumerate(range(174, 215, 4)):
    for _bj, _by in enumerate((-11.25, -5.5, -1.5)):
        if (_bj == 0 and _bx == 174) or (_bj == 1 and 178 <= _bx <= 186):
            continue
        if _bj == 2 and _bx > 182:
            continue
        stock_rack(_bx, _by, 180*((_bi+_bj) % 2), (.84, .82, .76, .71)[_bi % 4])
    if _bx < 184 or _bx > 188:
        rack_plate('B%02d' % (_bi+1), (_bx, .56 if _bx < 184 else -3.44, 3.2), 90)

# Deep storage. The west bank frames two entrances to the local-power bay.
# East of the patrol turn the low picking bays take the place of five aisles.
zone('08 High bay/C - Deep storage')
# Cap the walkable bays on their existing solid footprint. Only the four
# C2 bays at the gallery end are lower than the normal stock line.
_gallery_tops = {(147, 14): 7.16, (151, 14): 8.90, (155, 14): 10.65, (161, 14): 10.65,
                 (161, 18): 10.65, (165, 18): 10.65, (171, 18): 10.65, (175, 18): 10.65,
                 (176, 22): 12.60, (180, 22): 12.60}
for _bi, (_by, _bblocks) in enumerate((
        (10, ((166, 2), (177, 2), (193, 1), (197, 1))),
        (14, ((145, 3), (159, 3), (174, 2))),
        (18, ((145, 2), (159, 2), (169, 2), (178, 1))),
        (22, ((145, 3), (159, 3), (174, 2))),
        (26, ((145, 3), (160, 3), (185, 3), (200, 1), (211, 1))))):
    for _bj, (_bx, _bcount) in enumerate(_bblocks):
        for _bk in range(_bcount):
            _cx = _bx+2+4*_bk
            _cap = _gallery_tops.get((_cx, _by))
            _scale = _cap/15 if _cap else (.77, .83, .71, .84, .79)[_bi]
            stock_rack(_cx, _by, 90+180*((_bi+_bj+_bk) % 2), _scale)
            if _cap:
                box((_cx, _by, _cap-.045), (4, 2, .09), 'M_Steel', False)
                for _side in (-1, 1):
                    box((_cx, _by+_side, _cap-.14), (4, .024, .20), scale_rust, False)
        rack_plate('C%d-%02d' % (_bi+1, _bj+1), (_bx-.05, _by, 2.54), 180)

# One continuous soffit and two side plates leave a 1.64 x .94 m bore.
# Column shoes and splice plates sit outside the clear bore.
zone('08 High bay/Under-rack service runs')
for _cx, _cy, _dx, _dy in _runs:
    _yaw = 0 if _dx else -90
    # Keep the cover tag on the load-bearing slab alone, outside the
    # instanced stock and the runtime kit bindings.
    _soffit = actor(u.StaticMeshActor, 'Service run soffit', (_cx, _cy, 1.07), _yaw, tags=['CrawlCover'])
    setmesh(_soffit.static_mesh_component, cube, 'M_Steel', True)
    _soffit.set_actor_scale3d(V(8, 2, .26))
    for _side in (-1, 1):
        box((_cx-_dy*_side*.91, _cy+_dx*_side*.91, .47), (8, .18, .94), patina, yaw=_yaw)
    for _end in (-1, 1):
        _fx, _fy = _end*_dx, _end*_dy
        _ex, _ey = _cx+4*_fx, _cy+4*_fy
        _face = _yaw + (180 if _end < 0 else 0)
        for _side in (-1, 1):
            _px, _py = _ex-_fy*_side*.91, _ey+_fx*_side*.91
            box((_px, _py, .085), (.23, .18, .17), scale_rust, False, yaw=_face)
            box((_px, _py, 1.035), (.09, .17, .32), scale_rust, False, yaw=_face)
            for _z in (.94, 1.12):
                box((_px+.05*_fx, _py+.05*_fy, _z), (.025, .045, .045), patina, False, yaw=_face)
        # A little spill inside the run reveals the floor beyond the uprights.
        point((_ex-.58*_fx, _ey-.58*_fy, .43), color=cold, power=.38, radius=2.35)

# A short picking apron meets the opening in the gallery rail. The top and
# the face are one solid for hand traces. Keep the floor lane clear beneath.
zone('08 High bay/C2 - Gallery pick')
mark('RightBlackout', (147.8, 12, 7.16))
box((147.8, 12.5, 6.56), (2.40, 1, 1.20))
for _bx in (146.72, 148.88):
    box((_bx, 12.5, 5.57), (1.43, .14, .14), scale_rust, False, yaw=90, pitch=-47)
    box((_bx, 12.01, 6.55), (.14, .06, 1.15), patina, False)
    for _bz in (6.16, 6.89):
        box((_bx, 11.968, _bz), (.061, .033, .061), scale_rust, False)
# Paired fork pockets on the receiver, with worn lower flanges.
for _bx in (147.31, 148.29):
    box((_bx, 11.99, 6.35), (.39, .041, .21), scale_rust, False)
    box((_bx, 11.965, 6.36), (.315, .016, .123), enamel, False)
    box((_bx, 11.95, 6.28), (.39, .075, .032), patina, False)
point((146.91, 11.35, 7.84), color=amber, power=.94, radius=4.8)
point((152.58, 14.44, 10.86), color=cold, power=.74, radius=5.6)

# Two interrupted roller runs. Jump the 95 cm gaps or pull back onto
# either lip from the dropped bed. Both patrol lanes remain open below.
for _bx, _by in ((158, 14), (168, 18)):
    for _side in (-1, 1):
        box((_bx+_side*.7375, _by, 10.05), (.525, 2, 1.20))
        for _dy in (-.83, .83):
            box((_bx+_side*.47, _by+_dy, 9.89), (.06, .23, .46), scale_rust, False)
    box((_bx, _by, 9.40), (.95, 2, .28))
    for _dx in (-.33, -.11, .11, .33):
        box((_bx+_dx, _by, 9.54), (.11, 1.92, .04), patina, False)
    for _dy in (-.95, .95):
        box((_bx, _by+_dy, 9.17), (2.08, .10, .22), scale_rust, False)
    point((_bx-.31, _by+.55, 10.05), color=amber, power=.44, radius=3.8)
floor(161, 163, 15, 17, 10.65, mat='M_Steel')
floor(174.5, 176.5, 19, 21, 10.65, mat='M_Steel')
for _bx, _by in ((162, 16), (175.5, 20)):
    for _side in (-1, 1):
        box((_bx+_side*.89, _by, 10.27), (.16, 2, .36), patina)
    rail(_bx+.94, _by-1, _bx+.94, _by+1, 10.65)
point((176.44, 20.22, 12.85), color=cold, power=.77, radius=5.9)

# Turn above the local-power roof. The last five steps land flush on
# C5, outside the hoist footprint of both rear receiving stacks.
floor(180, 182, 23, 27, 12.60, mat='M_Steel')
for _bx in (180.10, 181.90):
    box((_bx, 25, 12.18), (.18, 4, .44))
rail(180.06, 23, 180.06, 26.94, 12.60)
rail(180.06, 26.94, 182, 26.94, 12.60)
rail(181.94, 23, 181.94, 25, 12.60)
stairs(182, 185, 26, 2, 12.60, 11.85)
point((181.25, 25.88, 13.66), color=amber, power=1.05, radius=5.6)

# Every loose load, including the ones on the racks, belongs to the same
# pickable series. The default NoTraversal tag is for doors and fixtures.
# Resting cargo needs the same handholds as the permanent steel around it.
_freight_count = 0


def freight(x, y, z=0, width=1.6, depth=1., height=1.16, yaw=0):
    global _freight_count
    key = 'Freight%d' % _freight_count
    _freight_count += 1
    scale = (width/1.6, depth, height/1.16) if yaw % 180 == 0 else (depth/1.6, width, height/1.16)
    load = mesh('Cargo', (x, y, z), yaw=yaw, scale=scale, solid=True, key=key)
    load.set_editor_property('tags', ['OpeningAuthor', 'Kit_'+key])


zone('08 High bay/Transfer lane')
mark('TransferA', (190, -.8, 0))
mark('TransferB', (208, -.8, 0))
# The intake and S4 carry the same sealed, ribbed steel case. Present the
# long ribbed face to the gallery, just as on the keeper side of S4.
seal_size = (3.9/1.6, 3.55, 3.8/1.16)
mark('BayThreshold', (144.35, 3, 6))
mark('IntakeLoad', (161.85, -.38, 0))
freight(190, -.8, 0, 3.55, 3.9, 3.8, 90)
for _bx in (190, 208):
    # Recessed scale plates sit flush with the slab.
    box((_bx, -.8, .003), (3.80, 4.15, .006), patina, False)
    for _side in (-1, 1):
        box((_bx+1.79*_side, -.8, .009), (.11, 3.96, .008), 'M_Steel', False)

# Leave the shadow of each spreader clear even with the adjacent load down.
# The transfer patrol can pass on either side of the crated assemblies.
for _bx, _by, _bw, _bd, _bh, _yaw in (
        (154, 4.3, 1.14, 1.72, 1.96, 90), (156.62, 4.52, 1.12, 1.6, 1.16, 90),
        (159, 2.12, 1.6, 1., 1.16, 0), (169.2, 3.83, 1.65, 1.82, 2.15, 90),
        (172.04, 3.6, 1., 1.6, 1.16, 90), (179.5, 3.82, 2.36, 1.6, 1.98, 0),
        (182.6, 3.67, 1.6, 1., 1.16, 0), (189.65, 3.86, 1., 1.6, 1.16, 90),
        (194.77, 3.81, 1.3, 1.6, 2.02, 90), (197.5, 3.14, 1.6, 1., 1.16, 180),
        (178.5, -5.5, 1., 1.6, 1.16, 90)):
    freight(_bx, _by, 0, _bw, _bd, _bh, _yaw)
for _bx, _by, _byaw in ((153, 7.4, 0), (175, 3.8, 90), (186, 3.8, 0),
                         (192, -13.30, 180), (149, 28.45, 180)):
    mesh('Trolley', (_bx, _by, 0), yaw=_byaw, solid=True)
dust((187, 16, 1.12), (15, 1.6, 2.20))

# All Grid fixtures and their drops stay above the bridge's travel envelope.
zone('08 High bay/Grid')
for _bx, _by, _bpower, _brange, _bshadow in (
        (151, 3.8, 10, 28, False), (159, 10.5, 11, 28, True),
        (166, 3.8, 11, 30, False), (179, 3.8, 11, 29, True),
        (193, 3.8, 11, 30, False), (207, 3.8, 10, 28, False),
        (153, 16, 9, 28, False), (178, 16, 9, 27, False),
        (192, 24, 8, 25, True), (207, 20, 7, 24, False),
        (166.5, -4.55, 10, 27, False), (190, -8.35, 9, 27, False)):
    # Keep the full switchable lighting circuit. The shed's high pendants
    # scatter far less light into the air than the low production fixtures.
    for _dx in (-.58, .58):
        box((_bx+_dx, _by, 21.97), (.025, .025, .9), iron, False)
    mesh('StripLight', (_bx, _by, 21.52))
    _light = actor(u.SpotLight, 'Grid', (_bx, _by, 21.41), 0, -90, ['Grid']).light_component
    _light.set_mobility(u.ComponentMobility.MOVABLE)
    _light.set_editor_properties(dict(use_inverse_squared_falloff=False, attenuation_radius=_brange*100.,
                                      source_radius=6., light_falloff_exponent=2.2, inner_cone_angle=12.,
                                      outer_cone_angle=29., volumetric_scattering_intensity=.22))
    _light.set_cast_shadows(_bshadow)
    _light.set_light_color(C(*cold, 1))
    _light.set_intensity(_bpower*.35)

# The fault bay has two open sides. A lit label and a view under the canopy
# are visible on the return leg of the deep-storage patrol.
zone('08 High bay/C5 - Local power')
wall(174.2, 24.9, 174.2, 28, 0, 3.65)
wall(181.8, 26.65, 181.8, 29.95, 0, 3.65)
floor(174.1, 181.9, 24.8, 30, 3.76, mat='M_Steel')
for _bx in (175.13, 180.87):
    mesh('RibPanel', (_bx, 29.87, 0), yaw=-90, scale=(1, .61, .89))
mesh('Breaker', (178.1, 29.86, .59), yaw=-90, scale=(1, 1.15, 1.03), solid=True)
mesh('UtilityRun', (178.1, 29.86, 2.66), yaw=-90, scale=(.65, 1, .54))
box((178.1, 29.32, 2.44), (1.55, .1, .27), solid=False)
box((178.1, 29.255, 2.44), (1.36, .035, .12), '/Game/Arrival/Works/M_Window', False)
mark('Fuse', (178.1, 27.5, 0), yaw=90)
sign('LIGHTING   /   08', (178.1, 29.48, 2.14), yaw=-90, size=.205, color=mint)
box((178.02, 24.9, 3.61), (4.72, .18, .83), solid=False)
sign('LOCAL POWER', (178.02, 24.78, 3.61), yaw=-90, size=.43, color=mint)
lamp((178.1, 26.2, 3.32), color=mint, power=1.28, radius=5.1, angle=63)
point((177.9, 29.02, 2.34), color=mint, power=.86, radius=3.3)
locker(175.23, 29.26, 0, -90)
locker(176.17, 29.26, 0, -90)
box((180.58, 29.19, .46), (1.58, .77, .92))
prop('EnamelCup', (180.28, 29, .94))
prop('Tin', (181.02, 29.17, .94))
sign('CALL S4   /   EXT 116', (180.58, 29.68, 1.47), yaw=-90, size=.125, color=cold)

# Racks use one solid UBX up to the walkable cap. Keep the cap on the same
# collision component as the face so both hand traces find the same support.
# Low weigh tables have rigid sheet aprons and welded feet instead of pallets.
def picking_bay(x1, x2, y1, y2, top, reverse=False):
    x, y = (x1+x2)/2, (y1+y2)/2
    w, d = x2-x1, y2-y1
    if top >= 7:
        across = w > d
        scale = (d/2, w/4, top/15) if across else (w/2, d/4, top/15)
        mesh('Rack1500', (x, y, 0), yaw=90*across+180*reverse, scale=scale, solid=True)
        box((x, y, top-.045), (w, d, .09), 'M_Steel', False)
    else:
        apron = top if top < 3.5 else 1.43
        box((x, y, top-apron/2), (w, d, apron))
        if top > apron:
            for px in (x1+.16, x2-.16):
                for py in (y1+.16, y2-.16):
                    mesh('Pier600', (px, py, 0), scale=(.3, .3, (top-apron)/6), solid=True)
            for py in (y1+.18, y2-.18):
                box((x, py, top-apron-.12), (w-.32, .19, .24), patina, False)
        # Replace paint bands with folded corner guards on the scale skirts.
        for px in (x1+.092, x2-.092):
            for py in (y1+.092, y2-.092):
                box((px, py, top-apron*.55), (.204, .204, apron*.78), scale_rust, False)


# The dock faces the centre patrol. The spreader's two-metre jaw fits
# around each of the three loose loads. A narrow fixed bed alongside
# each load preserves the climb if that particular shelf has been emptied.
zone('08 High bay/C1 - Weighbridge')
freight(188.8, 8.70, 0, 3.30, 2.10, 1.16, 180)
picking_bay(185.36, 187.10, 7.65, 9.75, 1.16)
picking_bay(185.36, 190.50, 9.80, 11.75, 2.26)
picking_bay(187.00, 190.50, 11.75, 14.15, 3.97)
picking_bay(187.00, 190.50, 15.10, 21.40, 3.97)
# A recessed roller bed catches a missed jump. There is room to step out.
box((188.75, 14.625, 2.78), (3.5, .95, .28))
for _by in (14.29, 14.51, 14.73, 14.95):
    box((188.75, _by, 2.92), (3.38, .11, .04), patina, False)
picking_bay(190.50, 195.30, 16.97, 21.40, 5.07)
freight(193.60, 18.20, 5.07, 3.30, 2.16)
box((193.625, 20.37, 5.65), (3.35, 2.06, 1.16))
# Ventilated access panel below the first scale.
box((186.24, 7.64, .54), (.88, .05, .61), enamel, False)
for _i in range(5):
    box((186.21, 7.602, .415+.062*_i), (.56, .046, .022), patina, False)
point((187.4, 7.44, 1.57), color=amber, power=.86, radius=4.8)
point((190.1, 17.68, 5.63), color=amber, power=.88, radius=5.1)

zone('08 High bay/C4 - Stock rotation')
picking_bay(195.30, 197.70, 16.97, 21.40, 7.40)
picking_bay(195.30, 197.70, 21.40, 23.90, 8.52, True)
picking_bay(197.70, 200.45, 21.40, 23.90, 10.27)
picking_bay(201.40, 205.95, 21.40, 23.90, 10.27, True)
box((200.925, 22.65, 9.06), (.95, 2.50, .26))
for _by in (21.47, 23.83):
    box((200.925, _by, 8.85), (.95, .13, .22), patina)
picking_bay(201.40, 205.95, 19.00, 21.40, 10.27)
freight(202.75, 20.20, 10.27, 2.56, 2.22, 1.16, 90)
box((205.025, 20.20, 10.85), (1.85, 2.40, 1.16))
picking_bay(200.00, 205.95, 16.85, 19.00, 12.56, True)
point((197.16, 22.23, 10.44), color=cold, power=1.51, radius=6.7)
point((202.68, 19.83, 13.42), color=cold, power=1.24, radius=5.7)

# Two independent receiving stacks climb to the back row. The cases sit
# on level steel, with 5 cm clearance each side of the open spreader.
# They remain ordinary movable freight. C1 is the permanent bypass.
zone('08 High bay/C5 - Rear picking')
freight(186.25, 22.66, 0, 3.30, 2.12, 1.71)
picking_bay(187.90, 189.40, 21.60, 23.72, 3.43)
picking_bay(189.40, 192.70, 21.60, 23.72, 3.43)
freight(191.05, 22.66, 3.43, 3.30, 2.12, 1.74, 180)
picking_bay(192.70, 195.30, 21.60, 23.72, 6.92)
freight(211, 18.03, 0, 3.30, 2.12, 1.71, 180)
picking_bay(209.35, 212.65, 19.09, 21.60, 3.43)
picking_bay(209.35, 212.65, 21.60, 23.72, 3.43)
freight(211, 22.66, 3.43, 3.30, 2.12, 1.74)
picking_bay(205.95, 209.35, 21.60, 23.72, 6.92)
picking_bay(205.95, 210.80, 23.72, 27, 8.60, True)
# Interleave low and high bays across the C5 spine. Bridge the two rows
# at their ends, leaving the central roller gap below the walking surface.
for _x1, _x2 in ((197, 200), (204, 205.95)):
    picking_bay(_x1, _x2, 23.90, 27, 10.27)
for _bx in (187, 191, 195, 202):
    box((_bx, 26, 11.805), (4, 2, .09), 'M_Steel', False)
    for _by in (24.99, 27.01):
        box((_bx, _by, 11.72), (4, .024, .17), scale_rust, False)
for _bx, _by in ((188.65, 21.58), (211, 19.07)):
    point((_bx, _by-.25, 3.46), color=amber, power=.58, radius=4.4)
point((203.72, 25.60, 12.62), color=cold, power=.86, radius=5.4)

# The back-to-back bank projects above normal stock height. A worker
# can crouch before stepping onto the spine and stay low until the far lip.
# At its crest the travelling steel at 18.40 leaves 1.37 m headroom.
zone('08 High bay/C3 - Upper rack')
picking_bay(197.70, 200.00, 16.85, 19.00, 13.67)
picking_bay(197.70, 200.00, 14.30, 16.85, 14.80, True)
picking_bay(195.05, 197.70, 11.80, 16.85, 15.98)
picking_bay(197.70, 202.10, 11.80, 14.30, 15.98, True)
for _i in range(6):
    _x1, _x2 = 197.70+.32*_i, 202.10-.32*_i
    box((199.90, 13.05, 15.98+.175*(_i+.5)), (_x2-_x1, 2.50, .175))
mark('DuckPoint', (199.85, 13.05, 17.03))
picking_bay(202.10, 203.74, 11.80, 14.30, 15.98)
picking_bay(202.10, 203.74, 9.40, 11.80, 15., True)
# Six service treads down to the gallery. No capsule perch on the rack seam.
for _i in range(5):
    _rise = (5-_i)*.98/6
    box((202.92, 11.64-.32*_i, 15+_rise/2), (1.64, .32, _rise))
point((203.46, 13.95, 16.72), color=amber, power=1.2, radius=5.1)

# A single docking gap on the back of the cab. The crossbeam takes the
# landing over the floor lane, with no struts in the path of the trolley.
zone('08 High bay/Service landing')
floor(201.75, 206.05, 5.45, 7.60, 15, mat='M_Steel')
floor(202.10, 204.60, 7.60, 9.40, 15, mat='M_Steel')
floor(203.74, 204.60, 9.40, 11.80, 15, mat='M_Steel')
for _bx in (202.18, 204.52):
    rail(_bx, 7.60, _bx, 11.78, 15)
    box((_bx, 8.50, 14.58), (.18, 1.80, .44))
rail(201.82, 5.52, 201.82, 7.53, 15)
rail(201.82, 5.52, 202.55, 5.52, 15)
rail(205.45, 5.52, 206.05, 5.52, 15)
rail(204.52, 7.53, 206.05, 7.53, 15)
for _bx in (201.99, 205.81):
    for _bz, _bh in ((0, 6), (6, 6), (12, 2.32)):
        mesh('Pier600', (_bx, 7.22, _bz), scale=(.39, .39, _bh/6), solid=True)
box((203.90, 7.22, 14.56), (4.28, .45, .48))
box((203.90, 5.56, 14.58), (4.28, .22, .44))
for _bx in (202.25, 205.55):
    box((_bx, 5.44, 14.59), (.25, .055, .39), scale_rust, False)
    for _bz in (14.48, 14.7):
        box((_bx, 5.405, _bz), (.065, .035, .065), patina, False)
mark('Start8', (204, 6.30, 15), yaw=-90)
mark('Hoist', (204, 6.30, 15), yaw=-90)
point((204, 6.15, 16.37), color=amber, power=1.84, radius=5.8)

# Four flights remain above a sheared lower run. A solid folded landing
# apron provides a grip at 1.76 m and three surviving steps rejoin the tower.
zone('08 High bay/Return flights')
for _i in range(4):
    _left, _right = (206.05, 212.37) if _i % 2 == 0 else (212.37, 206.05)
    _top = 15-3.16*_i
    stairs(_left, _right, 6.50+2.28*_i, 2.00, _top, _top-3.16)
for _x1, _x2, _y1, _y2, _z, _outside in (
        (212.37, 214.61, 5.45, 9.83, 11.84, 214.54),
        (203.81, 206.05, 7.73, 12.11, 8.68, 203.88),
        (212.37, 214.61, 10.01, 14.39, 5.52, 214.54),
        (203.81, 206.05, 12.78, 14.39, 2.36, 203.88)):
    floor(_x1, _x2, _y1, _y2, _z, mat='M_Steel')
    rail(_outside, _y1+.06, _outside, _y2-.06, _z)
    rail(_x1, _y2-.06, _x2, _y2-.06, _z)
    if _z > 3:
        rail(_x1, _y1+.06, _x2, _y1+.06, _z)
    for _by in (_y1+.17, _y2-.17):
        box(((_x1+_x2)/2, _by, _z-.35), (_x2-_x1, .24, .30))
        box((_outside, _by, (_z-.5)/2), (.20, .21, _z-.50))
    box((_outside, (_y1+_y2)/2, _z-.58), (.14, _y2-_y1, .16), patina)
    point(((_x1+_x2)/2, (_y1+_y2)/2, _z+1.50), color=cold, power=.79, radius=5.3)
box((204.93, 11.555, .88), (2.24, 1.01, 1.76))
for _i in range(3):
    _z = 1.91+.15*_i
    box((204.93, 12.18+.24*_i, _z-.11), (2.24, .24, .22))
for _side in (-1, 1):
    _bx = 204.93+_side*1.04
    box((_bx, 11.94, 1.66), (1.90, .12, .14), scale_rust, False, yaw=90, pitch=19)
    box((_bx, 11.72, 2.51), (2.38, .056, .06), patina, False, yaw=90, pitch=37)
    box((_bx, 12.54, 2.47), (.065, .065, 1.06), patina, False)
    # Splayed stringers and folded rails terminate on either side of the
    # grip. Two treads still hang from the longer west stringer.
    _run = 2.05 if _side < 0 else 1.42
    box((_bx+.18*_side, 11.02-_run/2, .79), (hypot(_run, 1.44), .14, .14),
        scale_rust, False, yaw=90-10*_side, pitch=degrees(atan2(1.44, _run)))
    box((_bx+.32*_side, 9.91, .21), (1.76, .07, .08), patina, False, yaw=90+14*_side, pitch=9)
for _by, _dz, _tilt in ((10.39, 1.10, -26), (10.02, .76, -41)):
    box((204.04, _by, _dz-.16), (.68, .25, .085), scale_rust, False, yaw=-13, pitch=_tilt)
for _bx, _by, _yaw in ((203.64, 8.67, -29), (204.20, 9.01, -14), (206.30, 9.59, 52)):
    box((_bx, _by, .041), (1.17, .27, .074), patina, False, yaw=_yaw)
point((204.93, 10.66, 1.96), color=amber, power=1.05, radius=4.2)

# S4 emergency stair. Approach the dock from the east with the load
# above the keepers. The cab's rear sill then sits 95 cm off the lip.
# The final 2.36 m drop exceeds the worker's 2.10 m standing reach.
zone('08 High bay/S4 emergency exit')
mark('DockCab', (162, -8.10, 15), yaw=90)
mark('DockExit', (162, -5, 15), yaw=90)
floor(160.50, 163.50, -5.85, -4.18, 15, mat='M_Steel')
rail(160.56, -4.24, 163.44, -4.24, 15)
rail(163.44, -5.79, 163.44, -4.24, 15)
box((162, -5.87, 14.72), (3, .12, .42), scale_rust, False)
box((162.85, -4.28, 15.69), (.68, .07, .36), enamel, False)
sign('S4', (162.85, -4.32, 15.69), yaw=-90, size=.23, color=(.68, .59, .42))
point((162, -5.40, 16.23), color=cold, power=1.02, radius=4.3)
# The return stair runs against the west storage bank, leaving a clear
# view into the fire door recess from the entrance and the observation deck.
floor(153, 160.50, -5.85, -4.18, 15, mat='M_Steel')
for _y in (-5.79, -4.24):
    rail(153, _y, 160.50, _y, 15)
    box((156.75, _y, 14.64), (7.5, .15, .31), patina)
for _i in range(4):
    _west = _i % 2 == 0
    _z = 15-3.16*(_i+1)
    _start, _end, _by = (153, 146.68, -5) if _west else (146.68, 153, -6.61)
    stairs(_start, _end, _by, 1.40, _z+3.16, _z)
    _x1, _x2 = (144.64, 146.68) if _west else (153, 156)
    _outer = _x1+.06 if _west else _x2-.06
    floor(_x1, _x2, -7.35, -4.15, _z, mat='M_Steel')
    for _y in (-4.21, -7.29):
        rail(_x1, _y, _x2, _y, _z)
    rail(_outer, -4.21, _outer, -7.29 if _west or _i < 3 else -5.79, _z)
    if _i == 3:
        rail(_x1, -4.21, _x1, -5.79, _z)
    else:
        box(((_x1+_x2)/2, -5.80, _z-.32), (_x2-_x1, .14, .24), patina)
    point(((_x1+_x2)/2, -5.77, _z+1.24), color=cold, power=.58, radius=4.0)
for _bx, _height in ((144.77, 11.84), (155.87, 15)):
    for _by in (-4.36, -7.24):
        _top = 8.68 if _bx > 153 and _by < -6 else _height
        box((_bx, _by, _top/2), (.18, .18, _top))
# Brace the projecting landing back to the tower. A column under the
# end of the dock would obscure the emergency light from the gallery.
box((155.87, -5.64, 7.5), (.18, .18, 15))
for _by in (-4.36, -5.64):
    box((159.62, _by, 14.49), (7.68, .22, .30), patina)
    box((159.12, _by, 12.18), (hypot(6.5, 4.4), .22, .25), scale_rust,
        pitch=degrees(atan2(4.4, 6.5)))

# Use worn steel on the shared rail and stair details in LS8 alone.
# The invisible blockers and structural stair pieces stay in their own batches.
for _group in ('Observation deck', 'C2 - Gallery pick', 'Service landing',
               'Return flights', 'S4 emergency exit'):
    for _model, _material in ((service+'Rail200', None), (cube, iron)):
        _batch = ('08 High bay/'+_group, _model, _material, False)
        if _batch in parts:
            parts[_batch[0], _model, patina, False].extend(parts.pop(_batch))

# A hard-wired escape light on the far keeper faces both the gallery and
# the central aisle. Keep the entire door column open to the spreader.
zone('08 High bay/S4 lift')
mesh('Cargo', (166.5, -12.1, 0), scale=seal_size, solid=True, key='CargoLift')
_safety = '/Game/Kits/Wayfinding/M_EscapeGlass'
if not u.EditorAssetLibrary.does_asset_exist(_safety):
    _lib = u.MaterialEditingLibrary
    _glass = u.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_EscapeGlass', '/Game/Kits/Wayfinding', u.Material, u.MaterialFactoryNew())
    _glass.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    _lib.set_base_material_usage(_glass, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, True)
    _color = _lib.create_material_expression(_glass, u.MaterialExpressionConstant3Vector, -250, 0)
    _color.set_editor_property('constant', C(.105, 2.45, .96, 1.))
    assert _lib.connect_material_property(_color, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert u.EditorAssetLibrary.save_loaded_asset(_glass, False)

for _bx, _sign in ((163.06, 1), (169.94, -1)):
    for _bz, _h in ((0, 6), (6, 4.6)):
        mesh('Pier600', (_bx, -12.12, _bz), scale=(.68, .68, _h/6), solid=True)
    for _by in (-13.48, -10.6):
        box((_bx, _by, 5.27), (.54, .47, 10.54))
        box((_bx, _by+.24, 5.25), (.14, .10, 10.48), patina, False)
        box((_bx, _by, 1), (.67, .57, 2), scale_rust)
        box((_bx+.72*_sign, _by, 6.22), (1.40, .42, .42))
        box((_bx+1.413*_sign, _by, 6.22), (.15, .52, .58), patina)
    box((_bx, -12.06, 10.48), (.58, 3.45, .24))
    # Vertical guide, worn end stop and caged maintenance light.
    box((_bx, -10.225, 2.24), (.52, .19, 3.85), patina, False)
    box((_bx, -10.19, 4.67), (.55, .50, .72), scale_rust, False)
    box((_bx, -9.985, 4.64), (.34, .18, .46), '/Game/Kits/Horizon/M_Sodium', False)
    for _z in (4.49, 4.64, 4.79):
        box((_bx, -9.88, _z), (.42, .045, .023), patina, False)
    point((_bx, -9.70, 4.43), color=(1., .50, .20), power=3.8, radius=6.6)
    box((_bx, -10.31, 7.98), (1.30, .11, 1.08), enamel, False)
    sign('S4', (_bx, -10.23, 7.98), yaw=90, size=.67, color=(.78,.63,.36))
    # The rolled-up fire shutter and jambs sit behind the load. Daylight
    # from the powered passage is visible above it even with grid power out.
    _jx=166.5-1.67*_sign
    box((_jx, -14.14, 2.39), (.26, .32, 4.78), patina, False)
    box((_jx, -14.015, 2.39), (.11, .13, 4.78), scale_rust, False)
box((166.5, -14.12, 4.70), (3.77, .35, .39), enamel, False)
for _z in (4.49, 4.38):
    box((166.5, -14.12, _z), (3.16, .21, .078), patina, False)
for _dx in (-1.20, 1.20):
    box((166.5+_dx, -14.94, 4.10), (.10, 1.76, .13), scale_rust, False)
    point((166.5+_dx, -14.4, 4.12), color=(.21, .98, .58), power=4.5, radius=3.8)

# Old enamel light box with a recessed stencil, terminal box and conduit.
# Its battery circuit is independent of Grid and GridTube.
box((169.94, -10.1, 5.97), (.22, 1.35, .24), scale_rust, False)
box((169.94, -10.21, 6.99), (.43, .23, .62), patina, False)
box((169.94, -10.27, 8.86), (.064, .06, 3.25), enamel, False)
def escape_face(dx, dz, w, h, depth, paint, outset=0., pitch=0.):
    box((169.82+.866*dx-.5*outset, -9.36+.5*dx+.866*outset, 6.02+dz),
        (w, depth, h), paint, False, yaw=30, pitch=pitch)
escape_face(0, 0, 2.54, 1., .24, patina)
escape_face(0, .53, 2.74, .085, .56, scale_rust)
escape_face(0, 0, 2.35, .82, .045, enamel, .138)
for _x in (-1.11, 1.11):
    for _z in (-.35, .35):
        escape_face(_x, _z, .046, .046, .06, scale_rust, .16)
for _x in (-.95, .25, .79):
    escape_face(_x, 0, .093, .584, .036, _safety, .18)
for _z in (-.25, 0, .25):
    escape_face(-.79, _z, .41, .084, .036, _safety, .18)
for _p in (-57, 57):
    escape_face(-.20, 0, .664, .09, .036, _safety, .18, _p)
escape_face(.79, .252, .48, .091, .036, _safety, .18)
point((169.43, -8.97, 6.18), color=(.12, 1., .47), power=3.6, radius=5., tag='EmergencyS4')
point((166.5, -8.65, 3.10), color=(1., .60, .31), power=2.58, radius=5.55)

# Quiet service landing behind the load. The north back panel is the next seam.
zone('09 S4/Personnel return')
floor(162, 171, -20, -14, 0)
floor(162, 171, -20, -14, 5.22, mat='M_Steel')
wall(162, -20, 171, -20, 0, 5)
wall(162, -20, 162, -14, 0, 5)
wall(171, -20, 171, -14, 0, 5)
mesh('UtilityRun', (162.14, -17, 2.67))
mesh('RibPanel', (166.5, -19.86, 0), yaw=90, solid=True)
for _bx in (164.89, 168.11):
    box((_bx, -19.76, 2.03), (.19, .34, 4.06))
box((166.5, -19.76, 4.1), (3.4, .34, .19))
box((166.5, -19.65, 2.22), (2.43, .14, .82))
plaque('Line', (166.5, -19.55, 2.22), 90, 2.36)
mesh('Breaker', (168.9, -19.87, .64), yaw=90, solid=True)
locker(170.23, -15.68, 0, 180)
locker(170.23, -16.64, 0, 180)
supply(164.06, -16.85)
lamp((166.5, -17.5, 4.79), color=mint, power=3.4, radius=8, angle=59)
point((166.5, -14.81, 2.45), color=mint, power=.84, radius=4.8)
mark('Clear', (166.5, -17.5, 0), yaw=-90)

# Centre lines retain at least .8 m to the nearest solid rack or pallet.
zone('08 High bay/Patrol markers')
path(1, [(158, 16, 0), (183.5, 16, 0), (183.5, 24, 0), (158, 24, 0)])
path(3, [(192.5, 5.9, 0), (164.2, 5.9, 0), (164.2, 1.8, 0), (192.5, 1.8, 0)])


# Hidden movement probes only. Actions belong to the take-off point and
# its yaw faces the next landing.
zone('00 System/Traversal checks')


def bay_route(prefix, nodes):
    for i, (x, y, z, *action) in enumerate(nodes):
        key = prefix+str(i)
        yaw = -90
        if i+1 < len(nodes):
            nx, ny = nodes[i+1][:2]
            yaw = degrees(atan2(ny-y, nx-x))
        probe = mark(key, (x, y, z), yaw)
        if action:
            probe.set_editor_property('tags', ['OpeningAuthor', 'Kit_'+key, 'Tap'+action[0]])


bay_route('BayWalk', [
    (148.60, 3, 6), (148.60, 10.50, 6), (162.40, 10.50, 0), (164.20, 10.50, 0),
    (164.20, 5.90, 0), (188.80, 5.90, 0),
    (188.80, 6.96, 0, 'Step'), (188.80, 9.11, 1.16, 'Step'),
    (188.80, 11.06, 2.26, 'Grip'), (188.80, 13.82, 3.97, 'Jump'),
    (188.80, 18.20, 3.97), (189.81, 18.20, 3.97, 'Step'),
    (191.26, 18.20, 5.07, 'Step'), (194.61, 18.20, 6.23, 'Step'),
    (196.50, 18.20, 7.40), (196.50, 20.71, 7.40, 'Step'),
    (196.50, 22.65, 8.52), (197.01, 22.65, 8.52, 'Grip'),
    (200.12, 22.65, 10.27, 'Jump'), (202.75, 22.65, 10.27),
    (202.75, 21.99, 10.27, 'Step'), (202.75, 19.69, 11.43, 'Step'),
    (202.75, 17.93, 12.56), (200.69, 17.93, 12.56, 'Step'),
    (198.85, 17.93, 13.67), (198.85, 17.54, 13.67, 'Step'),
    (198.85, 15.57, 14.80), (198.39, 15.57, 14.80, 'Step'),
    (196.38, 15.57, 15.98), (196.38, 13.05, 15.98, 'Duck'),
    (199.85, 13.05, 17.03), (202.92, 13.05, 15.98, 'Rise'),
    (202.92, 9.82, 15), (202.92, 6.30, 15), (204, 6.30, 15)])
bay_route('BayReturn', [
    (204, 6.30, 15), (205.66, 6.50, 15), (213.50, 6.50, 11.84),
    (213.50, 8.78, 11.84), (204.93, 8.78, 8.68), (204.93, 11.06, 8.68),
    (213.50, 11.06, 5.52), (213.50, 13.34, 5.52), (204.93, 13.34, 2.36),
    (204.93, 10.36, 0), (204.93, 5.90, 0), (166.50, 5.90, 0),
    (166.50, -17.50, 0)])
bay_route('StairWalk', [
    (204.93, 10.36, 0, 'Grip'), (204.93, 11.55, 1.76), (204.93, 13.34, 2.36),
    (213.50, 13.34, 5.52), (213.50, 11.06, 5.52), (204.93, 11.06, 8.68),
    (204.93, 8.78, 8.68), (213.50, 8.78, 11.84), (213.50, 6.50, 11.84),
    (205.66, 6.50, 15), (204, 6.30, 15)])
_c5_return = [(199.31, 26, 10.27, 'Grip'), (202, 26, 11.85), (204.95, 26, 10.27),
              (204.95, 22.65, 10.27), (202.75, 22.65, 10.27)]
bay_route('RightWalk', [
    (148.60, 3, 6), (147.80, 11.31, 6, 'Step'), (147.80, 14, 7.16),
    (148.31, 14, 7.16, 'Grip'), (152.31, 14, 8.90, 'Grip'),
    (157.195, 14, 10.65, 'Jump'), (162, 14, 10.65), (162, 18, 10.65),
    (167.195, 18, 10.65, 'Jump'), (175.50, 18, 10.65),
    (175.50, 20.31, 10.65, 'Grip'), (175.50, 22, 12.60),
    (181, 22, 12.60), (181, 26, 12.60), (191, 26, 11.85), *_c5_return])
bay_route('AltWalk', [
    (186.25, 20.91, 0, 'Grip'), (186.25, 22.66, 1.71), (187.21, 22.66, 1.71, 'Grip'),
    (188.71, 22.66, 3.43, 'Grip'), (192.01, 22.66, 5.17, 'Grip'),
    (194.61, 22.66, 6.92, 'Grip'), (197.01, 22.66, 8.52, 'Grip'),
    (199.31, 22.66, 10.27), *_c5_return])
bay_route('EastWalk', [
    (211, 16.28, 0, 'Grip'), (211, 18.40, 1.71, 'Grip'),
    (211, 20.91, 3.43, 'Grip'), (211, 22.66, 5.17), (210.04, 22.66, 5.17, 'Grip'),
    (208, 22.66, 6.92), (208, 23.03, 6.92, 'Grip'),
    (208, 26, 8.60), (206.64, 26, 8.60, 'Grip'), (204.95, 26, 10.27),
    (204.95, 22.65, 10.27), (202.75, 22.65, 10.27)])
bay_route('DockWalk', [
    (162, -5, 15), (145.66, -5, 11.84), (145.66, -6.61, 11.84),
    (154.50, -6.61, 8.68), (154.50, -5, 8.68), (145.66, -5, 5.52),
    (145.66, -6.61, 5.52), (154.50, -6.61, 2.36), (157, -6.61, 0),
    (166.50, -6.61, 0), (166.50, -17.50, 0)])
for _i, (_cx, _cy, _dx, _dy) in enumerate(_runs):
    for _key, _along in (('In', -5), ('Mid', 0), ('Out', 5)):
        mark('Crawl%s%d' % (_key, _i), (_cx+_along*_dx, _cy+_along*_dy, 0), yaw=0 if _dx else -90)
