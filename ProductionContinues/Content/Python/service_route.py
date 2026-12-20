"""Fassadenzugang und Einbruch in die Pressenhalle, THALOS Tor 03."""
import math
import unreal as ue
from throwable import Throwable
from stamping import StampingLine
from workshop import smooth

V = ue.Vector
R = ue.Rotator
GS = ue.GameplayStatics
ROUTE_ROWS = (
    ('Fassadenweg', 'F3', 'Zur gesperrten Prüfung', 'inspection'),
    ('Fassadenweg', 'F4', 'Steinwurf vorbereiten', 'throw'),
    ('Fassadenweg', 'F5', 'Leiter herunterlassen', 'lower'),
    ('Fassadenweg', 'F6', 'Zum Wartungssteg', 'bridge'),
    ('Pressenhalle', 'P', 'Steg kippen', 'collapse'),
    ('Pressenhalle', 'B', 'Rettung am Band', 'belt'),
)


class ServiceRoute:
    def __init__(self, game):
        self.game = game
        self.parts = game.parts
        self.pawn = game.pawn
        self.player = game.player
        self.camera = GS.get_player_camera_manager(game.world, 0)
        self.stone = Throwable(game, self.parts['Stone'],
                               [self.parts['Arc'+str(i)] for i in range(32)])
        for sound in ('Cast','Impact','Rattle','Rung','Crack','Landing'):
            path = f'/Game/Kits/ServiceAccess/A_{sound}.A_{sound}'
            game.sounds[sound] = ue.load_object(None, path)
        self.locked = False
        self.climb = None
        self.line = StampingLine(self)

    def move(self, key, location):
        self.parts[key].set_actor_location(location, False, True)

    def lock(self):
        self.locked = True
        self.player.set_ignore_move_input(True)
        self.player.set_ignore_look_input(True)
        self.game.movement.stop_movement_immediately()

    def unlock(self):
        if self.locked:
            self.climb = None
            self.pawn.set_actor_enable_collision(True)
            self.game.movement.set_movement_mode(ue.MovementMode.MOVE_WALKING)
            self.locked = False
            self.player.set_ignore_move_input(False)
            self.player.set_ignore_look_input(False)

    def reset(self):
        self.unlock()
        self.camera.stop_camera_fade()
        self.stone.reset()
        self.released = False
        self.drop = None
        self.down = False
        self.line.reset()
        self.move('Guard', V(1752,-1200,262))
        self.parts['Release'].set_actor_hidden_in_game(True)
        self.ladder_height(232)

    def release(self):
        self.released = True
        self.move('Guard', V(1752,-1090,262))
        self.game.sound('Release',.4)
        self.game.next_rattle = self.game.time+1.1

    def ladder_height(self, bottom):
        self.move('Ladder', V(1805,-1200,bottom))
        self.move('LadderBlock', V(1806,-1200,bottom+123))
        self.move('Latch', V(1792,-1200,bottom+30))

    def strike(self, point):
        # The sliding section and its yellow catch share a collision box.
        if (self.released and self.drop is None and not self.down
                and 1786 <= point.x <= 1825 and abs(point.y+1200) <= 48
                and 225 <= point.z <= 426):
            self.drop = 0.
            self.game.sound('Rattle', .85)
            self.parts['Release'].set_actor_hidden_in_game(True)
            return True
        return False

    def lower(self, dt):
        self.drop = min(1., self.drop+dt/.95)
        t = self.drop
        bounce = 9*math.sin(math.pi*smooth(t,.84,1))
        self.ladder_height(232-228*min(1., (t/.84)**2)+bounce)
        if t >= 1:
            self.down = True
            self.drop = None

    def start_climb(self, pos):
        self.lock()
        self.game.movement.disable_movement()
        self.pawn.set_actor_enable_collision(False)
        self.origin = pos
        self.view = self.player.get_control_rotation()
        self.climb = 0.
        self.game.sound('Rung')

    def climb_step(self, dt):
        previous = self.climb
        self.climb += dt
        t = self.climb
        if int(t/.4) != int(previous/.4) and .4 <= t < 2.95:
            self.game.sound('Rung', .44)
        align = smooth(t,0,.49)
        rise = smooth(t,.35,2.95)
        step = smooth(t,2.63,3.55)
        turn = smooth(t,2.85,3.65)
        base = self.origin + (V(1743,-1200,99)-self.origin)*align
        sway = math.sin(t*7.85)*math.sin(rise*math.pi)
        self.pawn.set_actor_location(base+V(197*step,3*sway,420*rise+7*sway),False,True)
        self.player.set_control_rotation(R(
            yaw=self.view.yaw*(1-align)-90*turn,
            pitch=self.view.pitch*(1-align)+24*(align-step)+8*turn))
        if t >= 3.65:
            self.unlock()
            self.game.place(V(1940,-1200,520),-90)

    def update(self, dt, pos, eye, forward, rotation, held, pressed):
        if self.climb is not None:
            self.climb_step(dt)
            return None
        if self.line.active:
            self.line.update(dt,pressed)
            return None
        if 710 < pos.z < 960 and 3160 < pos.x < 3410 and abs(pos.y+1940)<106:
            self.line.start(eye,rotation)
            return None
        if self.drop is not None:
            self.lower(dt)
            return None
        if not self.released:
            if pos.x > 3070 and abs(pos.y)<156 and pos.z < 225:
                self.release()
            return None
        if self.down:
            if 1550 < pos.x < 1805 and abs(pos.y+1200)<105 and pos.z<185 and forward.x>.38:
                if 'E' in pressed:
                    self.start_climb(pos)
                return 'E'
            return None
        return self.stone.update(dt,eye,forward,rotation,held,pressed,self.strike)

    def debug(self, action):
        self.reset()
        game = self.game
        game.supply()
        game.entered = True
        game.phase = 'closed'
        game.parts['Watch'].set_actor_hidden_in_game(True)
        game.gate = game.last_gate = 0.
        game.move_pair('Gate',0,0)
        game.set_carts(True)
        game.door = 1.
        game.move_pair('Door',2100,158)
        game.open = False
        if action == 'inspection':
            game.place(V(2970,0,101),0)
            return
        self.release()
        if action == 'throw':
            game.place(V(1400,-919,100),-85)
            self.player.set_control_rotation(R(yaw=-85,pitch=-39))
        elif action == 'lower':
            game.place(V(1620,-1200,101),0)
            self.strike(V(1793,-1200,262))
            self.stone.actor.set_actor_hidden_in_game(True)
        elif action in ('bridge','collapse','belt'):
            self.down = True
            self.ladder_height(4)
            self.parts['Release'].set_actor_hidden_in_game(True)
            self.stone.actor.set_actor_hidden_in_game(True)
            game.place(V(2320,-1940,844),0)
            if action != 'bridge':
                self.line.start(V(3160,-1940,911),R(),belt=action=='belt')
