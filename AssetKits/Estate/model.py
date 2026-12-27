"""Build the parked estate in Blender. X forward, Z up, dimensions in cm."""
from math import cos, sin, pi
from pathlib import Path
import os
import re
import sys
import bpy
from mathutils import Vector, geometry

HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import finish
sys.path.pop(0)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01
bpy.context.preferences.filepaths.save_version = 0
finish.make(HERE)
material = bpy.data.materials.new('Estate')
material.use_nodes = True
nodes = material.node_tree.nodes
wire = material.node_tree.links.new
shader = nodes.get('Principled BSDF')
for name in ('T_Estate','T_Estate_RME'):
    tex = nodes.new('ShaderNodeTexImage')
    tex.image = bpy.data.images.load(str(HERE/(name+'.png')))
    tex.image.filepath_raw = '/'*len(tex.image.filepath)
    tex.image.filepath_raw = '//'+name+'.png'
    raw = (HERE/(name+'.png')).read_bytes()
    tex.image.pack(data=raw,data_len=len(raw))
    tex.interpolation = 'Closest'
    if name.endswith('RME'):
        tex.location = (-805,-340)
        tex.image.colorspace_settings.name = 'Non-Color'
        channels = nodes.new('ShaderNodeSeparateColor')
        channels.location = (-490,-340)
        wire(tex.outputs[0],channels.inputs[0])
        for i,k in enumerate(('Roughness','Metallic')):
            wire(channels.outputs[i],shader.inputs[k])
    else:
        tex.location = (-560,150)
        wire(tex.outputs[0],shader.inputs['Base Color'])

RED, TOP, SKIRT, BLACK, RUBBER, SILVER, STEEL, GAP = range(8)
SIDE, SCREEN, REAR, TURN, RIM, HEAD, TAIL, PLATE = range(8,16)
X,Y,Z = Vector((1,0,0)),Vector((0,1,0)),Vector((0,0,1))
vertices,faces,coords = {},[],[]
parts = []
def part(name):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(list(vertices),[],faces)
    mesh.update()
    assert not mesh.validate(), name
    uv = mesh.uv_layers.new(name='Estate')
    for loop,p in zip(uv.data,coords):
        loop.uv = p
    obj = bpy.data.objects.new(name,mesh)
    obj.data.materials.append(material)
    scene.collection.objects.link(obj)
    parts.append(obj)
    faces.clear()
    coords.clear()
    vertices.clear()


def face(points, tile, outward, uv=None):
    pts = list(map(Vector,points))
    n = geometry.normal(pts)
    assert abs(n.dot(outward)) > .0001,(points,outward)
    if uv is None:
        main = max(range(3),key=lambda i:abs(n[i]))
        p,q = [(1,2),(0,2),(0,1)][main]
        if tile in (RED,SKIRT) and main==1:
            uv=[((x+227)/450,max(.005,min(.996,(z-17)/(80 if tile==RED else 45)))) for x,y,z in pts]
        elif tile==TOP and main==2:
            uv=[((x+228)/456,(y+108)/216) for x,y,z in pts]
        else:
            def project(axis):
                low,high=min(v[axis] for v in pts),max(v[axis] for v in pts)
                return [(v[axis]-low)/max(high-low,16) for v in pts]
            uv=list(zip(project(p),project(q)))
    if n.dot(outward)<0:
        pts.reverse()
        uv=uv[::-1]
    faces.append([vertices.setdefault(tuple(p),len(vertices)) for p in pts])
    coords.extend(((tile%4*256+4.5+247*u)/1024,(tile//4*256+4.5+247*v)/1024) for u,v in uv)


def bar(a,b,width,height,tile,up=Z):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    if abs(axis.dot(up))>.999:
        up=X
    right=axis.cross(up).normalized()*width*.5
    top=right.cross(axis).normalized()*height*.5
    pts=[p+i*right+j*top for p in (a,b) for i in (-1,1) for j in (-1,1)]
    for inds,vec in [([0,1,3,2],-axis),([4,5,7,6],axis),([0,1,5,4],-right),
                     ([2,3,7,6],right),([1,3,7,5],top),([0,2,6,4],-top)]:
        face([pts[i] for i in inds],tile,vec)


def rect(func, a,b,c,d, tile,normal,flip=False):
    uv=[(0,0),(1,0),(1,1),(0,1)]
    face([func(a,c),func(b,c),func(b,d),func(a,d)],tile,normal,
         [(1-u,v) for u,v in uv] if flip else uv)


def hoop(profile,make_ring,normal):
    rings=[make_ring(r,h) for r,h,_ in profile]
    for (_,_,tile),a,b in zip(profile,rings,rings[1:]):
        for i,p in enumerate(a):
            k=(i+1)%len(a)
            face([p,a[k],b[k],b[i]],tile,normal(i,p,b[i]))


def wheel(x,s):
    count=20
    angles=[2*pi*i/count for i in range(count)]
    def ring(r,d):
        return [(x+cos(t)*r,s*d,30+sin(t)*r) for t in angles]
    def outward(i,p,q):
        radial = X*cos(angles[i])+Z*sin(angles[i])
        diff = Vector(q)-Vector(p)
        return radial*diff.y*s - Y*s*diff.dot(radial)
    hoop([(28,66,GAP),(33,68,RUBBER),(34,71,RUBBER),(34,84,RUBBER),
          (32,87,RUBBER),(28,88,RUBBER),(24,87.6,BLACK),(21,87,RUBBER),
          (20.6,88,STEEL),(19.8,88.4,SILVER),(19.2,87.7,STEEL),(18.7,87,0)],ring,outward)
    face(ring(28,66),GAP,-s*Y)
    face(ring(18.7,87),RIM,s*Y,[(.5+.499*cos(t),.5+.499*sin(t)) for t in angles])
    # Small dished center cap. Holes, ventilation and lug nuts are on the matching sheet.
    for i,t in enumerate(angles[::2]):
        def cap(a,d,r):
            return (x+r*cos(a),s*d,30+r*sin(a))
        q=t+pi/5
        face([cap(t,87,3.8),cap(q,87,3.8),cap(q,88,3.1),cap(t,88,3.1)],STEEL,s*Y)
    face([cap(t,88,3.1) for t in angles[::2]],SILVER,s*Y)
    part(('Rear' if x<0 else 'Front')+' wheel '+str(s))


# Curved belt, slightly kicked tail and the transition to the bonnet.
def shoulder(x):
    return 92-max(x-96,0)*.111+max(-x-100,0)*.026


def lower(a,b,s):
    bands=[(17,79,GAP),(20,86,SKIRT),(25,89,SKIRT),(49,90,BLACK),
           (52,90.3,SILVER),(53,90.1,SKIRT),(55,88,RED),(70,88,RED)]
    for (z,w,tile),(h,d,_) in zip(bands,bands[1:]):
        face([(a,s*w,z),(b,s*w,z),(b,s*d,h),(a,s*d,h)],tile,s*Y)


def arch(x,s):
    arc=[(-39,17),(-39,39),(-34,52),(-26,62),(-14,68),(0,70),
         (14,68),(26,62),(34,52),(39,39),(39,17)]
    for i,((a,h),(b,k)) in enumerate(zip(arc,arc[1:])):
        p=(x+a,88*s,h)
        q=(x+b,88*s,k)
        if b>a:
            pts=[p,q]
            if k<70:
                pts.append((x+b,88*s,70))
            if h<70:
                pts.append((x+a,88*s,70))
            face(pts,RED,s*Y)
        def lip(dx,z,d,w):
            return x+dx*(1-d/39),w*s,z-d*max(z-36,0)/34
        face([p,q,lip(b,k,2,91),lip(a,h,2,91)],TOP,s*Y)
        face([lip(a,h,2,91),lip(b,k,2,91),lip(b,k,2,64),lip(a,h,2,64)],
             GAP,Vector((-a,0,36-h)))
    face([(x+a,s*64,h) for a,h in arc],GAP,s*Y)


for s in (-1,1):
    for x in (-147,141):
        wheel(x,s)
        arch(x,s)
        part('Wheel housing '+str((x,s)))
    for a,b in [(-213,-186),(-108,102),(180,210)]:
        lower(a,b,s)
    for a,b in zip((-213,-100,96,185),(-100,96,185,210)):
        for za,zb,wa,wb in [(70,76,88,87.6),(76,1,87.6,85),(1,0,85,81)]:
            def point(x,z,w):
                return x,s*w,z if z>1 else shoulder(x)-z*3
            face([point(a,za,wa),point(b,za,wa),point(b,zb,wb),point(a,zb,wb)],RED,s*Y)
    # Split the rubbing strips at actual door gaps.
    for x in (-103,-9,94):
        for (z,w),(h,d) in zip([(20,86.6),(26,89.3),(55,90.5),(56,88.3),(75,88)],
                                [(26,89.3),(55,90.5),(56,88.3),(75,88),(92,85.5)]):
            face([(x-.46,w*s,z),(x+.46,w*s,z),(x+.46,d*s,h),(x-.46,d*s,h)],GAP,s*Y)
    for x in (-86,8):
        bar((x-10,88*s,78),(x+10,88*s,78),3,4.7,BLACK)
        bar((x-8,90*s,78.5),(x+8,90*s,78.5),2,2.4,STEEL)
        bar((x-7,91.1*s,79.4),(x+7,91.1*s,79.4),.6,.6,SILVER)
    for a,b in [(-213,-100),(-100,96)]:
        bar((a,s*83,shoulder(a)),(b,s*83,shoulder(b)),2,1.5,SILVER)
    part('Door skins and sills '+str(s))
bar((-212,0,31),(210,0,31),129,29,GAP)
for x in (-213,210):
    d=1 if x>0 else -1
    rect(lambda y,z:(x,y,z),-87,87,30,shoulder(x),RED,X*d)
for a,b in [(-213,-100),(-100,96)]:
    face([(a,-81,shoulder(a)),(b,-81,shoulder(b)),(b,81,shoulder(b)),
          (a,81,shoulder(a))],TOP,Z)
for s in (-1,1):
    def hood(x,w,d):
        return (x,s*w,shoulder(x)+d)
    for a,b in [(96,185),(185,210)]:
        for (w,h),(r,k) in zip([(0,2.4),(42,2.2),(65,1.7),(66,.7),(67,.65)],
                               [(42,2.2),(65,1.7),(66,.7),(67,.65),(81,0)]):
            face([hood(a,w,h),hood(b,w,h),hood(b,r,k),hood(a,r,k)],TOP if w!=66 else GAP,Z)
part('Floor and bonnet')


# Folded roof edges and pillars. A single side plane keeps brightwork flush.
def width(z):
    return 81-(z-92)*14/53


for s in (-1,1):
    def cabin(x,z,offset=0):
        return x,s*(width(z)+offset),z
    face([cabin(-213,shoulder(-213)),cabin(-100,92),cabin(96,92),
          cabin(33,145),cabin(-184,145)],TOP,s*Y)
    face([(-213,s*81,shoulder(-213)),cabin(-213,shoulder(-213)),cabin(-100,92)],TOP,Z)
    face([(-213,s*81,shoulder(-213)),cabin(-213,shoulder(-213)),cabin(-184,145)],TOP,-X)
    for outline,glass in [
            ([(-202,98),(-110,96),(-101,141),(-179,141)],SIDE),
            ([(-105,96),(-12,96),(-12,141),(-96,141)],SIDE),
            ([(-7,96),(84,96),(31,141),(-7,141)],SIDE)]:
        cx = sum(a for a,b in outline)/4
        cz = sum(b for a,b in outline)/4
        for shrink,offset,tile in [(0,.33,BLACK),(.025,.56,STEEL),(.047,.85,BLACK),(.092,1,glass)]:
            xy=[(a+(cx-a)*shrink,b+(cz-b)*shrink) for a,b in outline]
            face([cabin(a,b,offset) for a,b in xy],tile,s*Y,
                 [((a+208)/300,(b-95)/46) for a,b in xy])
    for p,q in [((-107,96),(-98,141)),((-10,96),(-10,141)),((-80,96),(-75,141))]:
        bar(cabin(*p,1.3),cabin(*q,1.3),3.7,1.8,BLACK,s*Y)
    bar(cabin(-183,144,1.4),cabin(34,144,1.4),2.6,2.4,BLACK)
    # Mirror neck and housing. Front-facing shell and recessed dark glass.
    face([cabin(62,97,1.5),cabin(84,97,1.5),cabin(63,114,1.5)],BLACK,s*Y)
    bar((71,77*s,100),(71,91*s,100),8,5,BLACK)
    base=[(69,83,98),(69,105,98),(69,106,108),(69,85,110)]
    lid=[(81,84,100),(78,103,100),(78,103,107),(81,86,108)]
    for arr in (base,lid):
        for i,(x,y,z) in enumerate(arr):
            arr[i]=(x,s*y,z)
    face(base,BLACK,-X)
    face(lid,TOP,X)
    for i,axis in enumerate((-Z,s*Y,Z,-s*Y)):
        n=(i+1)%4
        face([base[i],base[n],lid[n],lid[i]],BLACK if i==0 else TOP,axis)
    rect(lambda y,z:(68.7,s*y,z),86,104,99,107,STEEL,-X)
    part('Greenhouse '+str(s))

for s in (-1,1):
    profile=[(67,145,-184,33),(64,148,-182,31),(49,149.5,-180,29),(0,150,-180,29)]
    for (w,z,a,b),(d,h,c,e) in zip(profile,profile[1:]):
        face([(a,s*w,z),(b,s*w,z),(e,s*d,h),(c,s*d,h)],TOP,Z)
    for idx,axis in ((2,-X),(3,X)):
        face([(row[idx],s*row[0],row[1]) for row in profile]+[(profile[0][idx],0,145)],TOP,axis)
    # Slender low rail, stanchions with sloped feet.
    bar((-151,s*55,155.8),(10,s*55,155.8),4.6,3.4,BLACK)
    bar((-151,s*57.4,156),(10,s*57.4,156),.5,1.7,STEEL)
    for x,k in [(-151,-1),(-72,0),(10,1)]:
        bar((x,s*55,155),(x+12*k,s*55,149.5),5.2,4.4,BLACK)
        bar((x+12*k-6,s*55,149),(x+12*k+6,s*55,149),6,3,BLACK)
part('Roof and luggage rails')

for s,base_x,top_x,tile in [(1,96,33,SCREEN),(-1,-213,-184,REAR)]:
    base_z=shoulder(base_x)
    def pane(frac,t,offset):
        z=base_z+(145-base_z)*t
        return (base_x+(top_x-base_x)*t+s*offset,width(z)*frac,z)
    def glass(t0,t1,w,h,tile):
        rect(lambda y,t:pane(y,t,h),-w,w,t0,t1,tile,s*X)
    if s<0:
        face([(-213,-81,base_z),(-213,81,base_z),pane(1,1,0),pane(-1,1,0)],TOP,-X)
    else:
        glass(0,1,1,0,TOP)
    glass(.018,.973,.959,.45,BLACK)
    glass(.066,.936,.921,.87,tile)
    # Single sweeping wiper on the front and rear screens.
    bar(pane(.05,.048,2.1),pane(-.48,.152,2.1),1.6,1.5,BLACK)
    bar(pane(-.875,.18,2.7),pane(-.13,.124,2.7),2.4,1.4,BLACK)
    if s==1:
        bar((101,-61,94.1),(101,61,94.1),7,1.2,BLACK)
        for y in range(-57,58,4):
            bar((98,y,94.8),(104,y,94.8),1,.36,STEEL)
    part('Windscreen' if s>0 else 'Rear glass')

# Wraparound two-tone bumpers. The chrome strip follows the corner facets.
def bumper(s):
    outline=[(188,86),(205,88),(213,85),(218,75),(219,49),(219,0)]
    profile=[(19,-6,BLACK),(22,-4,SKIRT),(31,-1,SKIRT),(37,.5,BLACK),
             (44,1,SILVER),(45.2,1,SKIRT),(49,-1,SKIRT),(51,-7,0)]
    for side in (-1,1):
        for i,((x,y),(xx,yy)) in enumerate(zip(outline,outline[1:])):
            def vertex(x,y,z,d):
                return (s*(x+d*min(1,(x-188)/23)),side*(y+d*max(0,(y-70)/18)),z)
            for (z,d,tile),(h,e,_) in zip(profile,profile[1:]):
                face([vertex(x,y,z,d),vertex(xx,yy,z,d),vertex(xx,yy,h,e),vertex(x,y,h,e)],
                     tile,(s*X+side*Y))
    if s==1:
        for a,b in [(-66,-38),(-34,34),(38,66)]:
            rect(lambda y,z:(215.65+(z-22)/3,y,z),a,b,23,31,GAP,X)
            for z in (25,28):
                bar((215.9+(z-22)/3,a,z),(215.9+(z-22)/3,b,z),.7,1.1,BLACK)
    else:
        bar((-222,-58,17),(-193,-58,17),8,6,STEEL)
        bar((-227,-58,17),(-219,-58,17),7,4.3,GAP)
    part('Front bumper' if s==1 else 'Rear bumper and exhaust')


for s in (-1,1):
    bumper(s)


# Upright framed grille with a slight rake, separate center rib and dark grille slats.
def nose(y,z,d=0):
    return (218-(z-53)*.165+d,y,z)


def nose_panel(y0,y1,z0,z1,tile,d):
    rect(lambda y,z:nose(y,z,d),y0,y1,z0,z1,tile,X)


# The outer lenses sweep back farther than the nose. Stop the painted apron
# at the actual lamp openings. Keep the original continuous paint coordinates.
def apron(points):
    face(points,RED,X,[((y+84)/168,(z-49)/28) for x,y,z in points])


apron([nose(y,z,-2.5) for y,z in [(-37,49),(37,49),(37,77),(-37,77)]])
nose_panel(-37,37,52,81,BLACK,.1)
nose_panel(-36.5,36.5,53,80.6,SILVER,.45)
nose_panel(-34,34,55.3,78.6,GAP,.76)
for z in (57,61,65,69,73,77):
    nose_panel(-33.7,33.7,z,z+.63,STEEL,1.01)
for z in (59,64,69,74):
    bar(nose(-33.8,z,1.4),nose(33.8,z,1.4),.84,.93,SILVER)
for y in (-32,-26,-20,-14,-8,8,14,20,26,32):
    nose_panel(y-.22,y+.22,55.4,78.3,BLACK,.93)
bar(nose(0,55,1.75),nose(0,79,1.75),1.7,1.7,SILVER)
for s in (-1,1):
    # Lens wraps into the fender from a separate narrow amber corner light.
    def lamp(y,z,d):
        return (215.5-(z-57)*.14-.037*(y-38)+d,y*s,z)
    inner,outer = lamp(37,56,.05),lamp(85,56,.05)
    apron([nose(37*s,49,-2.5),nose(84*s,49,-2.5),outer,inner])
    face([nose(37*s,49,-2.5),inner,lamp(37,77,.05),nose(37*s,77,-2.5)],BLACK,s*Y)
    for a,b,c,d,offset,tile in [(37,85,56,77,.05,BLACK),(38,78.2,57,76,.36,STEEL),
                                 (39,77,58.5,75.5,.65,HEAD),(78.3,85,58,75.7,.69,TURN)]:
        rect(lambda y,z:lamp(y,z,offset),a,b,c,d,tile,X)
    face([lamp(85,58,.69),lamp(85,75.7,.69),(209,88.6*s,75.7),(209,89*s,58)],TURN,s*Y)
    face([(209,89*s,58),(209,88.6*s,75.7),(201,88.5*s,75.7),(201,89*s,58)],TURN,s*Y)
    # Keep the hood return above the lamp surround, with a continuous rubber
    # lip around the top of the wraparound indicator.
    corner=lamp(85,77,.05)
    face([lamp(37,77,.05),corner,(210,81*s,shoulder(210)),(210,38*s,81)],TOP,Z)
    face([(210,81*s,shoulder(210)),(210,87.6*s,76),corner],TOP,Z)
    face([corner,(210,87.6*s,76),(209,88.6*s,75.7),lamp(85,75.7,.69)],BLACK,s*Y)
    face([(210,88*s,49),nose(84*s,49,-2.5),outer,(210,88*s,56)],RED,s*Y)
    face([(210,88*s,56),outer,lamp(85,58,.69),(210,88*s,58)],RED,s*Y)
    face([(210,87*s,48),(210,88*s,49),nose(84*s,49,-2.5),(212,84*s,48)],SKIRT,Z)
    face([(210,87*s,46),nose(84*s,46,-2.5),nose(84*s,49,-2.5),(210,88*s,49)],SKIRT,s*Y)
    face([nose(84*s,46,-2.5),nose(84*s,49,-2.5),nose(0,49,-2.5),nose(0,46,-2.5)],SKIRT,X)
    bar((214,43*s,55),(212.7,73*s,55),1.2,1,BLACK)
    bar((212.9,71*s,55),(212.7,74*s,61),1.4,1.7,BLACK)
    face([nose(36.5*s,53),nose(36.5*s,80.6),(210,37*s,81),(210,37*s,53)],STEEL,s*Y)
face([nose(-36.5,80.6),nose(36.5,80.6),(209,36.5,81),(209,-36.5,81)],TOP,Z)
part('Headlamps and grille')

# Recessed registration, hatch seams, ribbed rear lenses and stainless sill.
for s in (-1,1):
    def tail(y,z,d=0):
        return (-218.5+.048*(y-37)+d,s*y,z)
    rect(lambda y,z:tail(y,z),36,85,57,77,BLACK,-X)
    rect(lambda y,z:tail(y,z,-.38),37,84.5,58.5,75.5,TAIL,-X)
    face([tail(84.5,58.5,-.38),tail(84.5,75.5,-.38),
          (-212,88.4*s,75.5),(-212,89*s,58.5)],TAIL,s*Y)
    face([(-212,89*s,58.5),(-212,88.4*s,75.5),(-202,88.4*s,75.5),(-202,89*s,58.5)],
         TAIL,s*Y,[(.45,0),(.45,1),(1,1),(1,0)])
    face([tail(36,77),tail(85,77),(-212,85*s,77),(-212,36*s,77)],TOP,Z)
    for a,b in [((36,49),(36,78)),((36,78),(70,81)),((70,81),(75,94))]:
        bar((-213.4,s*a[0],a[1]),(-213.4,s*b[0],b[1]),1.2,1.2,GAP)
    bar((-213.6,38*s,80),(-213.6,70*s,82),1,1.5,SILVER)
bar((-214.5,-35,66),(-214.5,35,66),4,24,SKIRT)
bar((-217,-32,76),(-217,32,76),3.5,3.7,BLACK)
bar((-219,-29,77.4),(-219,29,77.4),1,1.3,SILVER)
bar((-217,-10,52),(-217,10,52),2.4,3.2,BLACK)
part('Tailgate and rear lamps')
for s,x,z in [(1,221,41),(-1,-218,65)]:
    rect(lambda y,h:(x-s*.36,y,h),-27,27,z-6.7,z+6.7,BLACK,s*X)
    rect(lambda y,h:(x,y,h),-26,26,z-5.8,z+5.8,PLATE,s*X,s<0)
part('Registration plates')


# Save editable, independently selectable assemblies before flattening the FBX.
for area in bpy.context.screen.areas:
    if area.type == 'VIEW_3D':
        region = area.spaces.active.region_3d
        region.view_distance = 650
        region.view_location = (0,0,72)
        region.view_rotation = Vector((-5,7,-2.4)).to_track_quat('-Z','Y')
        area.spaces.active.clip_end = 20000
        area.spaces.active.shading.color_type = 'TEXTURE'
# Keep a blank native document name for the FBX exporter. Strip the factory
# startup screen's recent file-browser directory from the fixed-size field.
source = HERE/'Estate.blend'
bpy.ops.wm.save_as_mainfile(filepath=str(source),copy=True,compress=False,relative_remap=False)
data=source.read_bytes()
assert data.startswith(b'BLENDER')
home=os.fsencode(Path.home())
data=re.sub(re.escape(home)+rb'[ -~]{0,800}(?=\0)',
            lambda m: b'//' + bytes(len(m[0])-2),data)
assert home not in data
source.write_bytes(data)
