"""Shared metre-space terrain profile. s is distance beyond the asphalt apron."""
from math import sin, cos, exp, hypot
from random import Random
from bisect import bisect_right


steps=list(range(-48,-24,3))+list(range(-24,66))+list(range(66,145,3))
edges=[0,1,2.4,4,5,6,8,11,14,18,22,25,29,33,38,43,48,54,60,67,75,84,93,103,114,127,141,158,179,198]


def ease(t):
    t = min(1., max(0., t))
    return t*t*(3-2*t)


def lane(s):
    return 32*ease((s-3)/59)-13*ease((s-67)/44)


def grade(s):
    # A shallow crest, then a descent toward the mill in the basin.
    return .35*ease(s/10)-7*ease((s-9)/61)+.42*ease((s-78)/38)


def ground(s, y):
    x = s+40
    edge = abs(y-lane(s))-5
    verge = ease(edge/8)
    pad = ease(max(s,abs(y)-24)/12)
    west = 9*exp(-((y-35)/18)**2-((s-18)/20)**2)
    east = 15*exp(-((y+54)/24)**2-((s-10)/29)**2)
    island = 6*exp(-((y-13)/8)**2-((s-30)/10)**2)
    ridge = (10+5*sin(y*.064+1.5)+3*cos(s*.067))*ease((s-42)/54)
    escarpment = (15+9*sin(x*.047+y*.035))*ease((abs(y)-41)/43)
    ripple = (1.45*sin(.147*x+.06*y)+1.2*cos(.19*y+.033*x)
              +.6*sin(.37*x-.27*y)+.24*cos(.77*y+.4*x))
    return -.068 + grade(s) + pad*verge*(2+west+east+island+ridge+escarpment+ripple)


def root_height(s,y):
    # Match the four corners of the actual FBX. Either diagonal may be
    # chosen at triangulation, so use the lower of the two intersections.
    i=bisect_right(steps,s)
    a,b=steps[i-1:i+1]
    u=(s-a)/(b-a)
    offset=y-((1-u)*lane(a)+u*lane(b))
    side=1 if offset>=0 else -1
    j=bisect_right(edges,abs(offset))
    c,d=edges[j-1:j+1]
    v=(abs(offset)-c)/(d-c)
    p,q,r,t=[ground(x,lane(x)+side*z) for x in (a,b) for z in (c,d)]
    return min(p*(1-u-v+k)+q*(v-k)+r*(u-k)+t*k for k in (min(u,v),max(0,u+v-1)))


def wood():
    # Keep a wedge of open sky down-valley. Layer outlying stands beyond
    # the steeper roadside cutting, scattering seedlings near the front.
    r = Random(8631)
    for i in range(-10,26):
        for j in range(-25,25):
            s = (i+r.uniform(.1,.98))*4.8
            y = (j+r.uniform(.07,.92))*5.2
            x = -40-s
            if (s<2 and abs(y)<26) or abs(y-lane(s))<7 or x>-5:
                continue
            if s>4 and -.40*(s+14)<y<.105*(s+14):
                continue
            if r.random()<.14+.09*sin(y*.21+s*.18):
                continue
            close = hypot(x+21,y)<54 or (abs(y-lane(s))<11 and s<47)
            f = r.uniform(.63,1.52)*(.96+.12*cos(s*.14+y*.07))
            if s>48 and abs(y)<43:
                f *= .66
            yield r.choice(('Spruce','SilverFir')) if close else 'FarFir', (x,y,root_height(s,y)-.42),r.random()*360, (f,f,f*r.uniform(.84,1.28))
            if close and r.random()<.52:
                for _ in range(r.randint(1,3)):
                    xx,yy = x+r.uniform(-2.2,2.2), y+r.uniform(-2.2,2.2)
                    if abs(yy-lane(-40-xx))>5.6:
                        k=r.uniform(.12,.38)
                        yield 'SilverFir',(xx,yy,root_height(-40-xx,yy)-.16),r.random()*360,(k*1.6,k*1.6,k)
