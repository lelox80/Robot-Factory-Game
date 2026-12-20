"""Type A pursuit on the accessible side of Workshop's conveyor, in cm."""
import json
import math
import heapq
from pathlib import Path
import unreal as ue

# Rectangles of opaque fixtures, including the open service door.
COVER = ((-700,-385,-604,385), (-395,300,-117,400),
         (-413,-400,-187,-351), (-15,-400,91,-351),
         (-186,-400,-168,-254), (91,-10,157,150), (132,-127,154,-65))
# Workshop exit, corridor, pump room and the central machinery.
COVER += ((-700,400,-600,420),(-400,400,500,420),
          (-620,400,-600,1200),(-400,400,-380,1200),
          (-800,1180,-600,1200),(-400,1180,100,1200),
          (-820,1200,-800,2000),(100,1200,120,2000),
          (-800,2000,100,2020),(-340,1480,-100,1720))
# Reserve room for the robot's body around the bench, lockers and door.
BLOCK = tuple((x-36,y-36,X+36,Y+36) for x,y,X,Y in COVER) + (
    (32,-63,180,203), (105,-400,500,400))
CORNERS = ((28,-67),(28,207),(-227,-213),(-127,-213),
           (-434,260),(-77,260),(-455,-305))


def first_block(a,b,boxes):
    """Fraction along a segment where the nearest obstruction starts."""
    nearest = None
    for x,y,X,Y in boxes:
        lo,hi = 0.,1.
        for origin,delta,start,end in ((a[0],b[0]-a[0],x,X),(a[1],b[1]-a[1],y,Y)):
            if abs(delta)<1e-6:
                if not start<=origin<=end:
                    break
            else:
                u,v = (start-origin)/delta,(end-origin)/delta
                lo,hi = max(lo,min(u,v)),min(hi,max(u,v))
                if lo>hi:
                    break
        else:
            if nearest is None or lo < nearest:
                nearest = lo
    return nearest


def clear(a,b,boxes):
    return first_block(a,b,boxes) is None


def angle(a,b):
    return math.atan2(b[1]-a[1],b[0]-a[0])


def turn(delta):
    return (delta+math.pi)%(2*math.pi)-math.pi


ROUTE = ((-110,-170),(-335,-160),(-495,-70),(-495,180),
         (-500,520),(-500,1290),(-630,1820),(-8,1850),
         (-8,1320),(-500,1290),(-500,520),(-495,180),
         (-265,210),(-73,136),(-205,15))

# Visibility graph over the walkable corners. Only navigate to the last
# observed position, even when the player has already rounded the next corner.
NODES = tuple(dict.fromkeys(CORNERS+ROUTE+(
    (-554,1250),(-444,1250),(-444,244),(-554,244),
    (-390,1430),(-50,1430),(-390,1770),(-50,1770))))
EDGES = {a: [(math.dist(a,b),b) for b in NODES if a!=b and clear(a,b,BLOCK)]
         for a in NODES}

def waypoint(start,goal):
    if clear(start,goal,BLOCK):
        return goal
    queue=[(math.dist(start,a),a,a) for a in NODES if math.dist(start,a)>1 and clear(start,a,BLOCK)]
    heapq.heapify(queue)
    visited=set()
    best=float('inf')
    first=None
    while queue:
        cost,a,step=heapq.heappop(queue)
        if cost>=best:
            break
        if a in visited:
            continue
        visited.add(a)
        if clear(a,goal,BLOCK) and cost+math.dist(a,goal)<best:
            best=cost+math.dist(a,goal)
            first=step
        for length,b in EDGES[a]:
            if b not in visited:
                heapq.heappush(queue,(cost+length,b,step))
    return first or goal


HALF_FOV = math.radians(50)


class Pursuit:
    def __init__(self,links,world):
        self.links=links
        self.world=world
        self.run=json.loads(Path(__file__).with_name('zombie_run.json').read_text())
        self.walk=json.loads(Path(__file__).with_name('patrol.json').read_text())
        self.reset()

    def gait(self,walking):
        self.walking=walking
        data=self.walk if walking else self.run
        self.cycles=data['cycles']
        self.stride=data['stride']
        self.count=len(self.cycles[-1])
        self.phase=0.
        self.previous=None

    def reset(self):
        self.gait(False)
        self.step_index = 0
        self.route=None
        self.caught=False
        self.xy=(-110.,-297.76)
        self.heading=math.pi/2
        self.last=None
        self.phase=self.blend=self.memory=0.
        self.visible=False
        self.heard=False
        self.previous=None

    def advance(self,dt,eye,hidden,walk_steps,run_steps,noise_radius=0):
        target=(eye.x,eye.y)
        distance=math.dist(self.xy,target)
        delta=turn(angle(self.xy,target)-self.heading)
        seen=not hidden and abs(delta)<HALF_FOV and clear(self.xy,target,COVER)
        heard = not hidden and 0 < noise_radius and distance <= noise_radius
        self.heard = heard
        self.caught=seen and distance<=106
        if seen!=self.visible:
            ue.log('PURSUIT visible='+str(seen)+' at '+str(self.xy))
            self.visible=seen
        if seen or heard:
            self.route=None
            self.last=target
            # Allow time to turn around and navigate to a sound behind cover.
            self.memory = 10. if heard and not seen else 1.3
        else:
            self.memory -= dt
            if self.memory <= 0:
                self.last=None

        walking=self.last is None
        if walking!=self.walking:
            self.gait(walking)
        moved=0.
        if self.last is not None:
            dest=self.last
            gap=math.dist(self.xy,dest)
            margin=100 if seen else 8
            if gap>margin and not clear(self.xy,dest,BLOCK):
                dest=waypoint(self.xy,self.last)
                margin=0
            error=turn(angle(self.xy,dest)-self.heading)
            self.heading+=max(-5*dt,min(5*dt,error))
            if abs(error)<.75 and gap>margin:
                travel=min(dt*24*self.stride/self.count,math.dist(self.xy,dest)-margin,max(0,gap-(100 if seen else 8)))
                direction=angle(self.xy,dest)
                end=(self.xy[0]+math.cos(direction)*travel,self.xy[1]+math.sin(direction)*travel)
                if clear(self.xy,end,BLOCK):
                    self.xy=end
                    moved=travel
            if not seen and gap<=8:
                self.last=None
        else:
            # Patrol waypoints depend only on the robot position, never the locker.
            if self.route is None:
                options=[i for i,p in enumerate(ROUTE) if clear(self.xy,p,BLOCK)]
                if options:
                    self.route=min(options,key=lambda i:math.dist(self.xy,ROUTE[i]))
            if self.route is not None:
                dest=ROUTE[self.route]
                gap=math.dist(self.xy,dest)
                if gap<5:
                    self.route=(self.route+1)%len(ROUTE)
                else:
                    direction=angle(self.xy,dest)
                    error=turn(direction-self.heading)
                    self.heading+=max(-1.6*dt,min(1.6*dt,error))
                    if abs(error)<.32:
                        travel=min(74*dt,gap)
                        end=(self.xy[0]+math.cos(direction)*travel,self.xy[1]+math.sin(direction)*travel)
                        if clear(self.xy,end,BLOCK):
                            self.xy=end
                            moved=travel
                        else:
                            self.route=None
            else:
                self.heading+=dt*.68

        before=self.phase
        self.phase+=moved*self.count/self.stride
        self.blend=min(1.,max(0.,self.blend+(dt*6 if moved else -dt*6)))
        for k in range(int(before)+1,int(self.phase)+1):
            if k%self.count in ((7,21) if walking else (5,15)):
                steps = walk_steps if walking else run_steps
                stomp = steps[self.step_index % len(steps)]
                self.step_index += 1
                ue.GameplayStatics.play_sound_at_location(self.world,stomp,ue.Vector(*self.xy,12),
                    ue.Rotator(),volume_multiplier=.45 if walking else .72)
        self.draw()

    def draw(self):
        level=round(self.blend*5)
        index=int(self.phase)%self.count if level else 0
        state=(self.xy,self.heading,level,index)
        if self.previous==state:
            return
        self.previous=state
        yaw=self.heading-math.pi/2
        c,s=math.cos(yaw),math.sin(yaw)
        C,S=math.cos(yaw/2),math.sin(yaw/2)
        for name,actor in self.links.items():
            x,y,z,i,j,k,w=self.cycles[level][index][name]
            pos=ue.Vector(self.xy[0]+c*x-s*y,self.xy[1]+s*x+c*y,z+1)
            rot=ue.Quat(C*i-S*j,C*j+S*i,C*k+S*w,C*w-S*k).rotator()
            actor.set_actor_location_and_rotation(pos,rot,False,True)
