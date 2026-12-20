"""Workshop service hatch. Baked rigid transforms from A_Mixamo.blend at 24 Hz."""
import json
import math
from pathlib import Path
import unreal as ue

V = ue.Vector
HINGE = V(-178, -392, 0)
ORIGIN = V(-110, -484, 1)


def asset(name):
    return ue.load_object(None, f'/Game/Breach/{name}.{name}')


class Breach:
    def __init__(self, player, parts):
        self.player = player
        self.world = player.get_world()
        self.door = parts['Bulkhead0']
        self.stages = [asset('SM_Bulkhead'+str(i)) for i in range(5)]
        self.hammers = [asset(f'A_Hammer_{i}') for i in range(1, 5)]
        self.latch = asset('A_Latch')
        self.walk_steps = [asset(f'A_Metall_Gehen_{i}') for i in range(1, 5)]
        self.run_steps = [asset(f'A_Metall_Rennen_{i}') for i in range(1, 5)]
        data = json.loads(Path(__file__).with_name('actuator.json').read_text())
        self.hits = data['hits']
        self.steps = data['steps']
        self.frames = data['frames']
        self.links = {n: parts['A_'+n] for n in self.frames[0]}
        from pursuit import Pursuit
        self.pursuit = Pursuit(self.links,self.world)
        self.age = 0
        self.test = '-BreachTest' in ue.SystemLibrary.get_command_line()
        self.reset()
        ue.log('BREACH loaded')

    def reset(self):
        self.pursuit.reset()
        self.time = 0
        self.frame = -1
        self.running = False
        self.stage = 0
        self.door.static_mesh_component.set_static_mesh(self.stages[0])
        self.door.set_actor_location_and_rotation(HINGE,ue.Rotator(),False,True)
        self.pose(0)

    def pose(self, frame):
        for name, actor in self.links.items():
            x,y,z,qx,qy,qz,qw = self.frames[frame][name]
            rotation = ue.Quat(qx,qy,qz,qw).rotator()
            actor.set_actor_location_and_rotation(ORIGIN+V(x,y,z),rotation,False,True)

    def sound(self, clip, volume, pitch=1.0):
        ue.GameplayStatics.play_sound_at_location(self.world,clip,V(-110,-380,150),ue.Rotator(),
                                                 volume_multiplier=volume,pitch_multiplier=pitch)

    def update(self, dt, eye, forward, replay, concealed, noise_radius=0):
        if self.test:
            dt = 1/30
        old = self.age
        self.age += min(dt,.1)
        if self.test and self.age < 1:
            self.player.set_control_rotation(ue.Rotator(yaw=-99,pitch=-6))
        if replay:
            self.reset()
            self.running = True
        if not self.running:
            to = V(-110,-392,145)-eye
            distance = max(1,math.sqrt(to.x**2+to.y**2+to.z**2))
            facing = (forward.x*to.x+forward.y*to.y+forward.z*to.z)/distance
            if old < 5 <= self.age:
                self.sound(self.hammers[-1],.48,.85)
            if self.age < 2 or facing < .84 or distance < 145:
                return
            self.running = True
        if self.frame >= 216:
            self.pursuit.advance(min(dt,.1),eye,concealed,self.walk_steps,self.run_steps,noise_radius)
            return
        self.time += min(dt,.1)*24
        f = min(int(self.time),216)
        if self.frame == f:
            return
        self.pose(f)
        for i,h in enumerate(self.hits):
            if self.frame < h <= f:
                self.stage = i+1
                self.door.static_mesh_component.set_static_mesh(self.stages[self.stage])
                self.sound(self.hammers[i],.78+i*.07)
                ue.log('BREACH impact '+str(i+1))
        if self.frame < 111 <= f:
            self.sound(self.latch,.83,.81)
        for index,step in enumerate(self.steps):
            if self.frame < step <= f:
                self.sound(self.walk_steps[index % len(self.walk_steps)],.58)
        elapsed = max(0,f-self.hits[self.stage-1]) if self.stage else 100
        kick = (2+self.stage)*math.exp(-elapsed*.38)*math.cos(elapsed*1.35)
        t = min(1,max(0,(f-111)/14))
        yaw = 89*t*t*(3-2*t)
        if f>125:
            yaw += 3*math.sin((f-125)*.48)*math.exp(-(f-125)*.11)
        self.door.set_actor_location_and_rotation(HINGE+V(0,kick,0),ue.Rotator(yaw=yaw),False,True)
        if self.test and any(self.frame < k <= f for k in (12,24,93,109,136,145,160,177,192,208,218,260)):
            ue.SystemLibrary.execute_console_command(self.world,'shot')
            ue.log('BREACH shot '+str(f))
        self.frame = f
