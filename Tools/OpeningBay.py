"""LS8 and its S4 landing, in metres. Executed by the opening map builder.
The connector at x144 belongs to Dispatch. S4 can be extended north at y-20.
"""

# 12 m bays carry the roof, with two lower rails for the travelling crane.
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
rail(144.14, 11.94, 149.93, 11.94, 6)
for _bx in (144.85, 149.58):
    for _by in (-1.04, 8.79, 11.5):
        mesh('Pier600', (_bx, _by, 0), scale=(.54, .54, .96), solid=True)
stairs(162, 150, 10.5, 2.4, 0, 6)
mark('Start7', (148.6, 3, 6), yaw=0)
mark('Blackout', (162.4, 10.5, 0))
mesh('Breaker', (144.13, 7.3, 6.62))
mesh('Trolley', (145.15, -.64, 6), yaw=90, solid=True)
sign('LS8', (144.24, 8.75, 8.72), yaw=0, size=.9, color=cold)
sign('PICKING   >', (144.24, 8.75, 8.05), yaw=0, size=.28, color=amber)
sign('08', (150.09, 3, 4.62), yaw=0, size=.85, color=amber)
box((149.88, 3, 4.62), (.36, 3.2, 1.6), solid=False)
mesh('Cargo', (146, 6.33, 0), yaw=90, solid=True)
mesh('Cargo', (147.25, 6.65, 0), yaw=90, solid=True)
mesh('Cargo', (147.3, 6.56, 1.16), yaw=90)
dust((147.7, 4.9, 7.9), (4.4, 10.6, 3.6))
point((146.7, 4.6, 8.1), color=cold, power=.86, radius=5.8)

# North stacks leave a diagonal sightline between the hoist and the S4 gate.
# Different pallet count and orientation between the intake and dispatch banks.
zone('08 High bay/A - Returns')
for _bi, _bx in enumerate((146, 150, 154, 158)):
    for _bj, _by in enumerate((-11.25, -7.25, -1.7)):
        if _bj == 2 and _bx <= 150:
            continue  # Keep the observation deck and its piers clear.
        mesh('Rack1500', (_bx, _by, 0), yaw=180*((_bi+_bj) % 2),
             scale=(1, 1, (1.14, 1.04, .94, 1.1)[_bi]), solid=True)
    sign('A%02d' % (_bi+1), (_bx, -5.2 if _bx <= 150 else .35, 3.2), yaw=90, size=.46, color=cold)
zone('08 High bay/B - Cross picking')
for _bi, _bx in enumerate(range(174, 215, 4)):
    for _bj, _by in enumerate((-11.25, -5.5, -1.5)):
        if (_bj == 0 and _bx == 174) or (_bj == 1 and 178 <= _bx <= 186):
            continue
        if _bj == 2 and _bx > 182:
            continue
        mesh('Rack1500', (_bx, _by, 0), yaw=180*((_bi+_bj) % 2),
             scale=(1, 1, (1.11, 1.11, 1.04, .97)[_bi % 4]), solid=True)
    if _bx < 184 or _bx > 188:
        sign('B%02d' % (_bi+1), (_bx, .56 if _bx < 184 else -3.44, 3.2),
             yaw=90, size=.46, color=cold)

# The south bank has two-metre slots. Staggered interruptions let the player
# break sight without being trapped in a blind slot when the patrol doubles back.
zone('08 High bay/C - Deep storage')
for _bi, (_by, _bblocks) in enumerate((
        (10, ((166, 2), (177, 2), (188, 1))),
        (14, ((145, 3), (159, 3), (174, 2), (185, 2), (196, 2), (207, 2))),
        (18, ((145, 2), (159, 2), (169, 2), (178, 1), (185, 2), (196, 2), (207, 2))),
        (22, ((145, 3), (159, 3), (174, 2), (185, 2), (196, 1), (202, 3))),
        (26, ((145, 3), (160, 3), (185, 3), (200, 1), (207, 2))))):
    for _bj, (_bx, _bcount) in enumerate(_bblocks):
        for _bk in range(_bcount):
            mesh('Rack1500', (_bx+2+4*_bk, _by, 0), yaw=90+180*((_bi+_bj+_bk) % 2),
                 scale=(1, 1, (.85, 1.12, .94, 1.18, 1.04)[_bi]), solid=True)
        sign('C%d-%02d' % (_bi+1, _bj+1), (_bx-.05, _by, 2.54), yaw=180, size=.27, color=amber)

# Stock in transfer. Solid cover splits the exposed central lane into two paths.
zone('08 High bay/Transfer lane')
for _bx, _by, _byaw, _bheight in (
        (154, 4.3, 90, 2), (155.27, 4.52, 90, 1), (159, 2.12, 0, 1),
        (169, 3.83, 90, 2), (170.22, 3.6, 90, 1), (179.5, 3.82, 0, 2),
        (181.31, 3.67, 0, 1), (189.7, 3.86, 90, 1), (190.92, 3.81, 90, 2),
        (198, 10.65, 0, 2), (199.77, 10.71, 0, 1), (212.8, 3.2, 90, 1)):
    for _bk in range(_bheight):
        mesh('Cargo', (_bx, _by, 1.16*_bk), yaw=_byaw+180*_bk, solid=True)
for _bx, _by, _byaw in ((153, 7.4, 0), (175, 3.8, 90), (186, 3.8, 0),
                         (192, -13.30, 180), (149, 28.45, 180), (205.66, 12, 90)):
    mesh('Trolley', (_bx, _by, 0), yaw=_byaw, solid=True)
for _bx in (154, 166, 178, 190, 202):
    box((_bx, 3.8, 19.42), (.09, .09, 6.12), solid=False)
    box((_bx, 3.8, 16.36), (12, .12, .09), solid=False)
    for _by in (1.15, 6.7):
        for _bk in range(4):
            box((_bx-4.5+3*_bk, _by, .005), (1.73, .1, .008), mat='M_Wall', solid=False)
dust((177, 3.8, 2.25), (34, 5.2, 4.5))
dust((187, 16, 1.88), (35, 1.9, 3.74))

# Only the area lights go down. Control, exit and fault circuits stay readable.
zone('08 High bay/Grid')
for _bx, _by, _bz, _bpower, _brange, _bshadow in (
        (150, 3.8, 12, 6, 18, False), (159, 10.5, 11, 6, 17, True),
        (166, 3.8, 13, 7, 21, False), (179, 3.8, 13, 6, 20, True),
        (193, 3.8, 13, 7, 21, False), (207, 3.8, 13, 6, 18, False),
        (153, 16, 11, 5, 17, False), (178, 16, 11, 6, 16, False),
        (192, 24, 10, 5, 16, True), (207, 20, 10, 5, 16, False),
        (166.5, -4.55, 10, 6, 16, False), (190, -8.35, 10, 5, 16, False)):
    hang(_bx, _by, _bz, 22.42, cold, _bpower, radius=_brange, angle=47, shadow=_bshadow, tag='Grid')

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

# The operator faces west. A gap between B racks frames the raised load.
zone('08 High bay/Crane desk')
floor(201.5, 211.5, 0, 8.4, 3.5, mat='M_Steel')
stairs(194.5, 201.5, 6.5, 2.5, 0, 3.5)
for _bx in (202, 206.5, 211):
    for _by in (.5, 7.9):
        mesh('Pier600', (_bx, _by, 0), scale=(.54, .54, .55), solid=True)
rail(201.56, .06, 201.56, 5.25, 3.5)
rail(201.56, 7.75, 201.56, 8.34, 3.5)
rail(201.56, .06, 211.42, .06, 3.5)
rail(201.56, 8.34, 211.42, 8.34, 3.5)
rail(211.42, .06, 211.42, 8.34, 3.5)
for _bx in (202.18, 211):
    for _by in (.5, 7.94):
        mesh('Pier600', (_bx, _by, 3.5), scale=(.34, .34, .74), solid=True)
floor(201.51, 211.48, .02, 8.36, 8.12, mat='M_Steel')
mesh('RibPanel', (211.24, 2.2, 3.5), yaw=180, scale=(1, 1, 1.1), solid=True)
mesh('RibPanel', (211.24, 5.2, 3.5), yaw=180, scale=(1, 1, 1.1), solid=True)
mesh('UtilityRun', (211.06, 3.59, 5.82), yaw=180, scale=(.85, 1, .76))
mesh('Extractor', (211.06, 5.08, 3.86), yaw=180, solid=True)
locker(210.14, 1.7, 3.5, 180)
locker(210.14, 2.65, 3.5, 180)
mesh('/Game/Kits/ShiftDesk/HoistDesk', (203.06, 3.2, 3.5), solid=True)
mark('Hoist', (203.92, 3.2, 3.5), yaw=180)
mark('Start8', (205.1, 3.2, 3.5), yaw=180)
box((201.56, 4.21, 7.19), (.23, 8.35, 1.32), solid=False)
sign('CRANE    08', (201.41, 4.21, 7.19), yaw=180, size=.76, color=amber)
sign('RETURN   /   S4', (201.7, 4.21, 7.19), yaw=0, size=.4, color=amber)
lamp((204.08, 3.16, 7.68), color=amber, power=4.2, radius=8.5, angle=47, shadow=True)
point((202.68, 6.1, 5.15), color=amber, power=1.27, radius=5.7)
point((201.11, 3.58, 7.49), color=amber, power=1.5, radius=5.6)
point((195.32, 6.15, 1.02), color=red, power=.65, radius=2.7)
dust((206.43, 4.15, 5.48), (9.1, 7, 3.73))

# Telescoping side guides leave a clear human passage below the lift at +6m.
zone('08 High bay/S4 lift')
mesh('Cargo', (166.5, -12.1, 0), scale=(3.9/1.6, 3.55, 3.8/1.16), solid=True, key='CargoLift')
for _bx in (164.2, 168.8):
    for _bz in (0, 6, 12):
        mesh('Pier600', (_bx, -12.12, _bz), scale=(.62, .62, 1), solid=True)
    for _by in (-13.59, -10.52):
        box((_bx, _by, 9.11), (.5, .41, 18.22))
        box((_bx, _by+.21, 9), (.13, .12, 17.94), 'M_Wall', False)
        box((_bx, _by, 1), (.59, .54, 2))
    mesh('UtilityRun', (_bx, -12.1, 11.59), yaw=90, scale=(.65, .61, .62))
    box((_bx, -11.71, 20), (.61, 3.71, 4), solid=False)
for _by in (-12.9, -10.45):
    mesh('Truss1200', (166.5, _by, 17.89), scale=(.72, 1.42, 1.08))
    mesh('Truss1200', (166.5, _by, 20.25), scale=(.92, 1.6, 1.08))
    box((166.5, _by, 10.32), (5.71, .66, .72), solid=False)
box((166.5, -10.21, 8.05), (5.74, .33, 1.93), solid=False)
sign('S4', (166.5, -10, 8.06), yaw=90, size=1.48, color=amber)
box((166.5, -10.21, 9.23), (4.96, .18, .085), mat='/Game/Arrival/Works/M_Window', solid=False)
sign('PERSONNEL', (166.5, -13.78, 5.32), yaw=90, size=.37, color=mint)
point((166.5, -9.27, 8.6), color=amber, power=2.1, radius=5.7)
point((166.5, -9.63, 2.89), color=red, power=1.61, radius=5.2)
dust((166.5, -7, 2.45), (6.86, 4.7, 4.76))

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
path(2, [(184, -8.35, 0), (212, -8.35, 0), (212, -1.8, 0), (184, -1.8, 0)])
path(3, [(192.5, 5.9, 0), (164.2, 5.9, 0), (164.2, 1.8, 0), (192.5, 1.8, 0)])
