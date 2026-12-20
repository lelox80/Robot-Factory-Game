"""THALOS One, staff entrance. All dimensions in Unreal centimetres."""
import math
import unreal as ue
from debug_panel import DebugPanel, BG, AMBER, WHITE, RED
from workshop import FirstPerson, smooth
from service_route import ROUTE_ROWS, ServiceRoute

V = ue.Vector
R = ue.Rotator
GS = ue.GameplayStatics
CARTS = (('Linen', -1, 1972), ('Crates', 1, 1956))
ROWS = (
    ('Werkstor', 'One', 'Ankunft zurücksetzen', 'reset'),
    ('Werkstor', 'Two', 'Zur Sprechanlage', 'call'),
    ('Werkstor', 'Four', 'Zum Sicherungskasten', 'box'),
    ('Werkstor', 'Five', 'Strom wiederherstellen', 'supply'),
    ('Werkstor', 'Six', 'Tor öffnen', 'unlock'),
    ('Spieler', 'Three', 'Spieltempo', 'fast'),
    ('Atmosphäre', 'Eight', 'Nächste Durchsage', 'pa'),
    ('Personal', 'Nine', 'Zum Mitarbeitereingang', 'staff'),
    ('Personal', 'F2', 'Rollwagen wegräumen / zurück', 'carts'),
    *ROUTE_ROWS,
    ('Grafik', 'Seven', 'Fisheye', 'fisheye'),
    ('Grafik', 'Zero', 'Volumetrik', 'lighting'),
)


class Prompt(DebugPanel):
    def __init__(self, station):
        super().__init__(station)
        self.actor = station.hint
        self.bind()
        self.caption = None
        self.actor.set_actor_relative_location(V(19,0,-1.15),False,True)

    def show(self, caption, remaining=None):
        saving = remaining is not None
        if saving:
            caption = 'LEERTASTE'
        if self.caption == caption and not saving:
            return
        self.caption = caption
        self.actor.set_actor_hidden_in_game(not caption)
        if caption:
            self.actor.set_actor_relative_location(V(19,0,-4.1 if saving else -1.15),False,True)
            width = .081 if saving else max(.014, .006*len(caption))
            self.actor.set_actor_scale3d(V(1, width, .024 if saving else .012))
            ue.RenderingLibrary.clear_render_target2d(self.world, self.target, BG)
            canvas, _, context = ue.RenderingLibrary.begin_draw_canvas_to_render_target(self.world, self.target)
            try:
                if saving:
                    canvas.draw_line(ue.Vector2D(34,615),ue.Vector2D(34+652*remaining,615),
                                     50,AMBER if remaining>.33 else RED)
                canvas.draw_text(self.font, caption, ue.Vector2D(360,310 if saving else 360),
                                 ue.Vector2D(6.7,26) if saving else ue.Vector2D(.32/width,23),
                                 WHITE if saving else AMBER, centre_x=True, centre_y=True)
            finally:
                ue.RenderingLibrary.end_draw_canvas_to_render_target(self.world, context)


def in_reach(eye, forward, point, radius):
    delta = point - eye
    along = delta.dot(forward)
    return 0 < along < 182 and (delta - forward * along).length() < radius


class Arrival(FirstPerson):
    def __init__(self, player):
        self.world = player.get_world()
        self.parts = {}
        for actor in GS.get_all_actors_of_class(self.world, ue.StaticMeshActor):
            for tag in actor.get_editor_property('tags'):
                if str(tag).startswith('Arrival_'):
                    self.parts[str(tag)[8:]] = actor
        super().__init__(player, self.parts)
        for name in ('LeftMouseButton', 'RightMouseButton', *(row[1] for row in ROUTE_ROWS)):
            key = ue.Key()
            key.import_text(name)
            self.keys[name] = key
        self.debug = DebugPanel(self, ROWS)
        self.prompt = Prompt(self)
        self.aim = self.parts['Aim']
        snap = ue.AttachmentRule.SNAP_TO_TARGET
        self.aim.attach_to_component(self.camera, 'None', snap, snap, ue.AttachmentRule.KEEP_WORLD, False)
        self.aim.set_actor_relative_location(V(22,0,0), False, True)
        self.sounds = {key:ue.load_object(None,f'/Game/Arrival/A_{key}.A_{key}')
                       for key in ('Drizzle','Slide','Call','Relay','Shift0','Shift1')}
        self.rain_audio = GS.spawn_sound2d(self.world, self.sounds['Drizzle'], volume_multiplier=.59)
        for key in ('Plant','Wheels'):
            self.sounds[key] = ue.load_object(None,f'/Game/Arrival/Works/A_{key}.A_{key}')
        self.plant = GS.spawn_sound2d(self.world,self.sounds['Plant'],volume_multiplier=.24)
        self.splash_frame = None
        self.shelter = 0.
        self.time = 0.
        self.route = ServiceRoute(self)
        self.reset()
        self.player.set_control_rotation(R(pitch=11,yaw=-5))
        ue.log('ARRIVAL ready')

    def reset(self):
        self.route.reset()
        self.opened_box = False
        self.power = False
        self.phase = 'locked'
        self.gate = 0.
        self.last_gate = 0.
        self.door = 0.
        self.set_carts(False)
        self.parts['Watch'].set_actor_hidden_in_game(False)
        self.entered = False
        self.announcement = None
        self.next_shift = 0
        self.camera_turn = 0.
        self.next_rattle = 0.
        self.cover_angle = 0.
        self.parts['Cover'].set_actor_location_and_rotation(V(-94,-555,140),R(),False,True)
        self.parts['Power'].set_actor_hidden_in_game(True)
        self.parts['Ring'].set_actor_hidden_in_game(True)
        self.parts['Breaker'].set_actor_location(V(-84,-555,118),False,True)
        self.move_pair('Door', 2100, 0)
        self.move_pair('Gate', 0, 0)

    def set_carts(self, cleared):
        self.carts = {key:float(cleared) for key,_,_ in CARTS}
        for key,side,x in CARTS:
            self.move_pair(key,x,side*(224 if cleared else 54))

    def move_pair(self, key, x, y):
        for suffix in ('','Block'):
            actor = self.parts[key+suffix]
            actor.set_actor_location(V(x,y,actor.get_actor_location().z),False,True)

    def sound(self, key, volume=.6):
        GS.play_sound2d(self.world, self.sounds[key], volume_multiplier=volume)

    def announce(self):
        self.sound('Shift'+str(self.next_shift), .47)
        self.next_shift = 1 - self.next_shift
        self.announcement = self.time + 58

    def supply(self):
        self.opened_box = True
        self.power = True
        self.parts['Power'].set_actor_hidden_in_game(False)
        self.parts['Ring'].set_actor_hidden_in_game(False)
        self.parts['Breaker'].set_actor_location(V(-84,-555,143),False,True)

    def interact(self, eye, forward, use):
        if self.phase == 'locked' and eye.x < 0:
            if in_reach(eye,forward,V(-78,-260,141),43):
                if use:
                    if self.power:
                        self.phase = 'calling'
                        self.answer = self.time + 1.65
                        self.sound('Call')
                        return None
                    self.sound('Relay',.23)
                return 'E'
            if in_reach(eye,forward,V(-90,-555,138),54):
                if use and not self.power:
                    self.sound('Relay')
                    if self.opened_box:
                        self.supply()
                    else:
                        self.opened_box = True
                return None if self.power else 'E'
        if self.phase == 'calling':
            return None
        if self.entered and not self.door and min(self.carts.values()) < 1:
            # Intersect the actual trolley face so either one can be picked
            # independently, including while looking down at the lower shelf.
            for key,side,x in CARTS:
                if self.carts[key] or forward.x < .12:
                    continue
                depth = (x-38-eye.x)/forward.x
                hit = eye + forward*depth
                if 0 < depth < 165 and 8 < hit.z < 172 and 0 <= hit.y*side < 109:
                    if use:
                        self.carts[key] = .001
                        self.sound('Wheels')
                    return 'E'
        elif self.entered and not self.door and in_reach(eye,forward,V(2100,0,135),84):
            if use:
                self.sound('Relay')
                self.door = .01
            else:
                return 'E'
        if eye.x > 3070 and abs(eye.y)<175 and in_reach(eye,forward,V(3308,0,144),93):
            if use and self.time >= self.next_rattle:
                self.sound('Release',.48)
                self.next_rattle = self.time+1.2
            return 'E' if self.time >= self.next_rattle else None
        return None

    def animate_entry(self, dt, pos):
        if self.opened_box and self.cover_angle < 1:
            self.cover_angle = min(1., self.cover_angle + dt/.42)
            angle = 114*smooth(self.cover_angle,0,1)
            radians = math.radians(angle)
            location = V(-94-38*math.sin(radians),-593+38*math.cos(radians),140)
            self.parts['Cover'].set_actor_location_and_rotation(location,R(yaw=angle),False,True)
        if self.phase == 'calling' and self.time >= self.answer:
            self.parts['Watch'].set_actor_hidden_in_game(True)
            self.phase = 'opening'
            self.sound('Slide')
        if self.phase == 'opening':
            self.gate = min(1., self.gate + dt/3)
            if self.gate >= 1:
                self.phase = 'open'
        if self.phase == 'open' and pos.x > 125:
            self.phase = 'closing'
            self.sound('Slide',.47)
        if self.phase == 'closing':
            # Reverse if the player steps back into the gate.
            if pos.x < 85:
                self.phase = 'opening'
            else:
                self.gate = max(0., self.gate - dt/3)
                if self.gate <= 0:
                    self.phase = 'closed'
                    self.sound('Relay',.42)
        if not self.entered and pos.x > 125:
            self.entered = True
            self.announcement = self.time + 5.5
        if self.phase != 'locked' and self.gate != self.last_gate:
            self.move_pair('Gate',0,377*smooth(self.gate,0,1))
            self.last_gate = self.gate
        for key,side,x in CARTS:
            progress = self.carts[key]
            if 0 < progress < 1:
                progress = min(1.,progress+dt/1.22)
                self.carts[key] = progress
                self.move_pair(key,x,side*(54+170*smooth(progress,0,1)))
        if 0 < self.door < 1:
            self.door = min(1.,self.door+dt)
            self.move_pair('Door',2100,158*smooth(self.door,0,1))
        if self.announcement and self.time >= self.announcement:
            self.announce()

    def atmosphere(self, pos, dt):
        # Weather stays fixed to the yard even when viewed through the open door.
        for index,speed in enumerate((697,791,927,823)):
            offset = (self.time*speed+index*89) % 387
            self.parts['Drops'+str(index)].set_actor_location(V(-offset*.094,offset*.094,-offset),False,True)
        frame = int(self.time*15)%5
        if frame != self.splash_frame:
            for i in range(5):
                self.parts['Spatter'+str(i)].set_actor_hidden_in_game(i!=frame)
            self.splash_frame = frame
        inside = smooth(pos.x,1880,2220) if abs(pos.y)<350 or pos.x>2115 else 0
        if pos.y < -1500:
            inside = smooth(pos.x,2400,2720)
        self.shelter += (inside-self.shelter)*min(1.,dt*5)
        if self.rain_audio:
            self.rain_audio.set_volume_multiplier(.59-.49*self.shelter)
        if self.plant:
            self.plant.set_volume_multiplier(.22+.39*smooth(pos.x,-1050,2920))
        camera = self.parts['Camera']
        if self.entered:
            self.camera_turn = min(1., self.camera_turn + dt/4.5)
        yaw = 32*math.sin(self.time*.48) - 138*smooth(self.camera_turn,0,1)
        camera.set_actor_rotation(R(pitch=15,yaw=yaw),False)

    def debug_action(self, action):
        if action in (row[3] for row in ROUTE_ROWS):
            self.route.debug(action)
            return
        if action in ('call','box','staff','carts') and self.route.released:
            self.route.reset()
        if action == 'reset':
            self.place(V(-1350,-55,101),-5)
            self.player.set_control_rotation(R(pitch=11,yaw=-5))
            self.reset()
        elif action == 'call':
            self.place(V(-221,-260,100),0)
        elif action == 'box':
            self.place(V(-222,-555,100),0)
        elif action in ('supply','unlock'):
            self.supply()
            if action == 'unlock':
                self.phase = 'opening'
        elif action == 'staff':
            self.place(V(1820,-46,100),0)
        elif action == 'carts':
            cleared = min(self.carts.values()) < 1.
            if not cleared:
                self.place(V(1820,-46,100),0)
                self.door = 0.
                self.move_pair('Door',2100,0)
            self.set_carts(cleared)
        elif action == 'pa':
            self.announce()
        elif action == 'fast':
            self.fast = not self.fast
            self.pawn.custom_time_dilation = 2 if self.fast else 1
        elif action == 'fisheye':
            modes = tuple(self.lenses)
            self.set_lens(modes[(modes.index(self.lens_mode)+1)%len(modes)])
        elif action == 'lighting':
            self.accent_lighting = not self.accent_lighting
            ue.SystemLibrary.execute_console_command(self.world,f'r.VolumetricFog {int(self.accent_lighting)}')
        if action in ('reset','call','box','staff','unlock'):
            self.open = False

    def update(self, dt):
        dt = min(dt,.1)
        self.time += dt
        held = {name for name,key in self.keys.items() if self.player.is_input_key_down(key)}
        pressed = held - self.previous
        if self.route.line.window is not None and self.player.was_input_key_just_pressed(self.keys['SpaceBar']):
            pressed.add('SpaceBar')
        self.previous = held
        if 'F1' in pressed:
            self.open = not self.open
        if self.open and pressed:
            self.debug_action(self.debug.navigate(pressed))
        elif not self.open:
            for key,percent in (('One',28),('Two',40),('Three',100)):
                if key in pressed:
                    ue.SystemLibrary.execute_console_command(self.world,f'r.ScreenPercentage {percent}')
        if not self.route.locked:
            self.locomotion(dt,held,pressed)
        pos = self.pawn.get_actor_location()
        camera = GS.get_player_camera_manager(self.world,0)
        eye = camera.get_camera_location()
        rotation = camera.get_camera_rotation()
        forward = ue.MathLibrary.get_forward_vector(rotation)
        self.animate_entry(dt,pos)
        self.atmosphere(pos,dt)
        hint = self.route.update(dt,pos,eye,forward,rotation,
                                 set() if self.open else held, set() if self.open else pressed)
        obscured = self.open or self.route.locked
        self.aim.set_actor_hidden_in_game(obscured)
        caption = None if obscured else hint or self.interact(eye,forward,'E' in pressed)
        self.prompt.show(caption,None if self.open else self.route.line.window)
        self.debug.draw(dt,eye,forward,0)
