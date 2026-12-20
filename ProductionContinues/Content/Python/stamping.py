"""One clock drives the press, workpieces, belt ride and escape window."""
import math
import unreal as ue
from workshop import smooth

V = ue.Vector
R = ue.Rotator
BLACK = ue.LinearColor(0,0,0,1)
PIVOT = V(3040,-1940,744)
PRESS_X = 4580
BELT_Y = -1940
BELT_Z = -426
PITCH = 420
CYCLE = 4.3
DWELL = 1.32
FIRST_STOP = 6.05
SECOND_STOP = FIRST_STOP + CYCLE
TOUCHDOWN = 5.36
WINDOW_START = SECOND_STOP - 2.15
WINDOW_END = SECOND_STOP - .18


def feed(t):
    """Distance from an indexed stop with short acceleration and braking ramps."""
    phase = (t-FIRST_STOP) % CYCLE
    duration = CYCLE-DWELL
    travel = max(0.,phase-DWELL)
    ramp = .23
    if travel < ramp:
        travel = .5*travel*travel/ramp
    elif travel > duration-ramp:
        travel = duration-ramp-.5*(duration-travel)**2/ramp
    else:
        travel -= ramp*.5
    return PITCH*(math.floor((t-FIRST_STOP)/CYCLE)+travel/(duration-ramp))


def arc(a,b,t,duration):
    # Ballistic segment between successive impacts, in centimetres.
    return a+(b-a)*t+V(0,0,490*duration*duration*t*(1-t))


class StampingLine:
    def __init__(self,route):
        self.route = route
        self.game = route.game
        self.parts = route.parts
        self.treads = [self.parts['Tread'+str(i)] for i in range(30)]
        self.sheets = [(self.parts['Blank'+str(i)],self.parts['Drawn'+str(i)]) for i in range(4)]
        for name in ('Shear','Skid','Pipe','Hydraulics','Stamp','Chain','Tumble','Release'):
            path = f'/Game/Kits/Stamping/A_{name}.A_{name}'
            self.game.sounds[name] = ue.load_object(None,path)
        self.reset()

    def cue(self,name,volume=.72,pitch=1.):
        # Unreal owns these one-shots. Their components can expire between impacts.
        ue.GameplayStatics.play_sound2d(self.game.world, self.game.sounds[name],
                                        volume_multiplier=volume, pitch_multiplier=pitch)

    def reset(self):
        self.active = False
        self.escaped = False
        self.evade = None
        self.failed = False
        self.window = None
        self.t = 0.
        self.ramp(0.)
        self.parts['BridgeFloor'].set_actor_enable_collision(True)
        self.machine(0.)

    def ramp(self,angle):
        rotation = R(pitch=-angle)
        for key in ('DeckA','DeckB'):
            self.parts[key].set_actor_rotation(rotation,False)
        along = ue.MathLibrary.get_forward_vector(rotation)
        self.route.move('DeckB',PIVOT+along*200)
        return along

    def machine(self,t):
        phase = (t-FIRST_STOP)%CYCLE
        # The ram has a short downstroke and a slower hydraulic return.
        stroke = smooth(phase,.29,.55)-smooth(phase,.75,1.26)
        self.route.move('Ram',V(PRESS_X,BELT_Y,-184-233*stroke))
        spark = self.parts['Flakes']
        spark.set_actor_hidden_in_game(not .51<phase<.72)
        if .51<phase<.72:
            size = .78+smooth(phase,.51,.72)*.87
            spark.set_actor_scale3d(V(size,size,size))
        distance = feed(t)
        for i,tread in enumerate(self.treads):
            x = 3300+(i*60+30+distance)%1800
            tread.set_actor_location(V(x,BELT_Y,BELT_Z),False,True)
        for i,(blank,drawn) in enumerate(self.sheets):
            x = 3320+(i*PITCH+distance)%(4*PITCH)
            formed = x > PRESS_X+.01 or (abs(x-PRESS_X)<.01 and phase>=.55)
            blank.set_actor_hidden_in_game(formed)
            drawn.set_actor_hidden_in_game(not formed)
            part = drawn if formed else blank
            part.set_actor_location(V(x,BELT_Y,BELT_Z+2),False,True)

    def start(self,eye,rotation,belt=False):
        self.route.lock()
        self.game.movement.disable_movement()
        self.game.pawn.set_actor_enable_collision(False)
        self.game.announcement = None
        self.game.place(self.game.pawn.get_actor_location(),rotation.yaw)
        self.origin = eye
        self.pitch = rotation.pitch
        self.yaw = (rotation.yaw+180)%360-180
        self.active = True
        self.parts['BridgeFloor'].set_actor_enable_collision(False)
        if belt:
            self.retry()
        else:
            self.cue('Shear')

    def retry(self):
        self.t = TOUCHDOWN
        self.failed = False
        self.window = None
        self.ramp(40)
        self.machine(self.t)
        self.on_belt(self.t)
        self.cue('Landing',.47)
        self.route.camera.start_camera_fade(1.,0.,.39,BLACK,False,False)

    def view(self,eye,pitch,yaw,roll=0):
        self.game.player.set_control_rotation(R(pitch=pitch,yaw=yaw,roll=roll))
        # Restore the standing camera offset even if the player crawled onto the bridge.
        self.game.pawn.set_actor_location(eye-V(0,0,69),False,True)

    def falling(self,t):
        for hit,name,pitch in ((1.24,'Crack',.78),(1.72,'Skid',.85),
                               (3.48,'Pipe',1.),(4.37,'Pipe',.68)):
            if self.previous < hit <= t:
                self.cue(name,.79,pitch)
        if t < 2.85:
            angle = 4*smooth(t,.23,.49)+9*smooth(t,.62,.94)+27*smooth(t,1.22,1.95)
            angle += 2.5*math.sin(15*t)*smooth(t,.7,1.2)*(1-smooth(t,1.65,2.4))
            along = self.ramp(angle)
            grip = smooth(t,0,.92)
            slide = max(0.,(t-1.42)/1.43)**2
            distance = (self.origin.x-PIVOT.x)*(1-grip)+grip*132+268*slide
            height = (self.origin.z-PIVOT.z)*(1-grip)+grip*107-29*smooth(t,1.2,2.35)
            side = (self.origin.y-BELT_Y)*(1-grip)+8*math.sin(t*6)*grip
            pos = PIVOT+along*distance+V(0,side,height)
            self.view(pos,self.pitch*(1-grip)-angle-17*grip,
                      self.yaw*(1-grip)+6*math.sin(t*4)*grip,6*math.sin(t*6)*grip)
            return
        # Eye heights include the player's body above each 82 cm pipe.
        lip = V(3346,-1940,565)
        first = V(3510,-1952,385)
        second = V(3740,-1897,74)
        landing = V(self.ride_x(TOUCHDOWN),BELT_Y,BELT_Z+73)
        if t < 3.48:
            f = (t-2.85)/.63
            self.view(arc(lip,first,f,.63),-57-17*f,-6+17*f,-6-12*f)
        elif t < 4.37:
            f = (t-3.48)/.89
            self.view(arc(first,second,f,.89),-74+49*math.sin(math.pi*f),
                      11-27*math.sin(math.pi*f),-18+36*smooth(f,0,.66))
        else:
            f = (t-4.37)/.99
            self.view(arc(second,landing,f,.99),-74+39*math.sin(math.pi*f)+23*f,
                      11-15*f,18-38*smooth(f,0,.81))

    def ride_x(self,t):
        return 4074+feed(t)

    def on_belt(self,t):
        up = smooth(t,TOUCHDOWN,TOUCHDOWN+.8)
        impact = 9*math.sin((t-TOUCHDOWN)*19)*(1-up)
        position = V(self.ride_x(t),BELT_Y,BELT_Z+73-19*up+impact)
        pitch = -51+58*up+4*math.sin(t*3)+8*smooth(t,9.3,10.6)
        self.view(position,pitch,-4+4*up,-20+17*up+impact)

    def roll_off(self,t):
        # Carry the player's momentum through the dive and look back at the die.
        d = t-self.evade
        f = smooth(d,0,.86)
        start = self.ride_x(self.evade)
        end = min(4410,start+187)
        x = start+(end-start)*smooth(d,0,1.07)
        z = BELT_Z+54+38*math.sin(f*math.pi)-146*smooth(d,.35,.92)
        z += 101*smooth(d,1.,1.95)
        pos = V(x,BELT_Y-226*f,z)
        yaw = math.degrees(math.atan2(226,PRESS_X-end))
        self.view(pos,10-28*math.sin(f*math.pi)-12*smooth(d,.95,1.8),
                  yaw*smooth(d,.06,.91),-49*math.sin(f*math.pi))
        if t >= SECOND_STOP+1.36 and d >= 1.95:
            self.escaped = True
            self.game.place(V(end,BELT_Y-226,-482),yaw)
            self.route.unlock()

    def update(self,dt,pressed):
        if not self.active:
            return
        self.previous = self.t
        self.t += dt
        t = self.t
        self.machine(t)
        if t < TOUCHDOWN:
            self.falling(t)
            return
        if self.previous < TOUCHDOWN:
            self.cue('Landing',.62)
            self.route.camera.start_camera_fade(.83,0.,.43,BLACK,False,False)
        for offset,name in [(.09,'Hydraulics'),(.53,'Stamp'),(DWELL,'Chain')]:
            if math.floor((t-FIRST_STOP-offset)/CYCLE)>math.floor((self.previous-FIRST_STOP-offset)/CYCLE):
                self.cue(name,.8 if name=='Stamp' else .48)
        if self.escaped:
            return
        if self.failed:
            if t > SECOND_STOP+1.62:
                self.retry()
            return
        # Judge the input against the prompt on the last rendered frame.
        if self.window is not None and 'SpaceBar' in pressed:
            self.evade = t
            self.cue('Tumble')
        if self.evade is None and WINDOW_START <= t < WINDOW_END:
            self.window = (WINDOW_END-t)/(WINDOW_END-WINDOW_START)
        else:
            self.window = None
        if self.evade is not None:
            self.roll_off(t)
        elif t >= SECOND_STOP+.42:
            self.failed = True
            self.route.camera.start_camera_fade(0.,1.,.07,BLACK,False,True)
        else:
            self.on_belt(t)
