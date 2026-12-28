"""Rear checkpoint, descending spur road and forest, in metres.
Loaded by BuildOpening.sub. The playable yard ends at the closed boom.
"""
horizon='/Game/Kits/Horizon/'
land=root/'AssetKits/Horizon/land.py'
profile={}
exec(compile(land.read_text(encoding='utf8'),str(land),'exec'),profile)
zone('01 Yard/Outer perimeter')
for side in (-1,1):
    for x,w in span(-38,0,3):
        mesh(works+'Fence',(x,side*21,0),90,(1,w/3,1))
    block((-19,side*21,1.5),(38,.3,3))
    for y,w in span(4.5,21,3):
        mesh(works+'Fence',(-38,side*y,0),0,(1,w/3,1))
    # A heavier upright and a recessed gate hinge at the ends of the mesh.
    for y in (4.5,21):
        box((-38,side*y,1.23),(.18,.18,2.46),iron,False)
        box((-38,side*y,2.47),(.23,.23,.09),'M_Steel',False)
    block((-37.42,side*4.11,.55),(1.39,.58,1.1))
    point((-37.67,side*4.11,1.79),red,2.4,2.8)
block((-38,0,1.5),(.30,42,3))
block((-37.68,0,.81),(.24,7.93,.98))
mesh(horizon+'BoomGate',(-38,0,0))
# One raking pool across both painted arms, anchored on the public side.
box((-38.64,4.91,2.97),(.17,.17,5.94),iron,False)
box((-38.64,4.91,.54),(.29,.29,1.08),'M_Steel',False)
box((-38.64,4.18,5.89),(.13,1.58,.11),'M_Steel',False)
box((-38.64,4.47,5.51),(.96,.075,.075),iron,False,yaw=-90,pitch=42)
lamp((-38.64,3.54,5.67),(.96,.68,.39),3.7,11,45,-64,-51,True)
point((-36.8,-1.7,2.8),cold,.76,7)
zone('01 Yard/Spur road')
for piece in ('ForestRidge','SpurRoad','RoadPosts'):
    mesh(horizon+piece,(0,0,0))
# The curve catches the cool storm light beyond the amber checkpoint.
point((-52,1.8,4.2),cold,.92,12)
zone('01 Yard/Tree line')
for name,pos,angle,scale in profile['wood']():
    mesh(horizon+name,pos,angle,scale)
# Fill the old clear-cut without changing any existing trees or planting on asphalt.
stand=random.Random(437)
for row in range(4,27):
    s=row*4.4
    for index in range(-9,4):
        y=index*4.15+stand.uniform(-1.46,1.46)
        t=s+stand.uniform(-1.7,1.7)
        if not -.40*(t+14)<y<.105*(t+14) or abs(y-profile['lane'](t))<7.2:continue
        h=stand.uniform(.87,1.49)
        name=stand.choice(('SilverFir','Spruce')) if t<43 else 'FarFir'
        mesh(horizon+name,(-40-t,y,profile['root_height'](t,y)-.42),
             stand.uniform(0,360),(h,h,h*stand.uniform(.92,1.31)))
