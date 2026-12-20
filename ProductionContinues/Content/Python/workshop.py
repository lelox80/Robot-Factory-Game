import math
from typing import NamedTuple
import unreal as ue
from debug_panel import DebugPanel, KEYS

V = ue.Vector
LOCKERS = [(-647, y, 0) for y in range(-315,316,105)]
LOCKERS.extend((x,343,-90) for x in (-350,-256,-162))


class Gait(NamedTuple):
    speed: float
    half_height: float
    eye_drop: float
    stride: float
    volume: float
    hearing_radius: float


# Unreal distances are centimetres. Zero half-height uses the original capsule.
CRAWL = Gait(50, 36, 124, 38, .08, 0)
SNEAK = Gait(115, 60, 59, 56, .15, 0)
WALK = Gait(250, 0, 0, 89, .35, 500)
SPRINT = Gait(500, 0, 0, 134, .72, 1500)


def target_locker(eye, forward):
    for x,y,yaw in LOCKERS:
        side = yaw != 0
        component = forward.y if side else -forward.x
        if component < .35:
            continue
        distance = ((y-42-eye.y) if side else (eye.x-x-42)) / component
        if 0 < distance < 165:
            point = eye + forward * distance
            lateral = point.x-x if side else point.y-y
            if abs(lateral) < 44 and 0 < point.z < 220:
                return x,y,yaw
    return None


def smooth(t, start, end):
    fraction = min(1.0, max(0.0, (t-start)/(end-start)))
    return fraction*fraction*(3-2*fraction)


class FirstPerson:
    def __init__(self, player, parts):
        self.player = player
        self.pawn = ue.GameplayStatics.get_player_pawn(player.get_world(),0)
        self.movement = self.pawn.get_component_by_class(ue.CharacterMovementComponent)
        self.transition = None
        self.hidden = False
        self.open = False
        self.fast = False
        self.accent_lighting = True
        self.lethal = True
        self.death = None
        self.fault = ue.load_object(None,'/Game/Hall/A_Fault.A_Fault')
        self.keys = {}
        self.previous = set()
        for name in ('E','F1','F2','R','C','LeftShift','RightShift') + KEYS:
            key = ue.Key()
            key.import_text(name)
            self.keys[name] = key
        self.menu = parts['Menu']
        self.hint = parts['Hint']
        self.menu.set_actor_scale3d(V(1,.32,.32))
        self.hint.set_actor_scale3d(V(1,.081,.020))
        camera = self.pawn.get_component_by_class(ue.CameraComponent)
        self.camera = camera
        self.view_mesh = camera.get_attach_parent()
        self.mesh_origin = self.view_mesh.get_editor_property('relative_location') + V(0,0,0)
        self.capsule = self.pawn.get_component_by_class(ue.CapsuleComponent)
        self.standing_height = self.capsule.get_unscaled_capsule_half_height()
        self.gait = WALK
        self.stance = WALK
        self.c_time = None
        self.eye_drop = 0.
        self.step_distance = 0.
        self.left_step = False
        self.boot = ue.load_object(None,'/Game/Hall/A_PlayerBoot.A_PlayerBoot')
        self.cloth = ue.load_object(None,'/Game/Hall/A_PlayerCloth.A_PlayerCloth')
        self.lenses = {
            'Aus': None,
            'Original': ue.load_object(None,'/Game/Lens/M_Fisheye.M_Fisheye'),
            'Invers': ue.load_object(None,'/Game/Lens/M_ReverseLens.M_ReverseLens'),
        }
        self.lens_mode = 'Aus'
        self.set_lens('Invers')
        snap = ue.AttachmentRule.SNAP_TO_TARGET
        for actor, height in ((self.menu,0), (self.hint,-6)):
            actor.attach_to_component(camera,'None',snap,snap,ue.AttachmentRule.KEEP_WORLD,False)
            actor.set_actor_relative_location(V(19,0,height),False,True)

    def change_stance(self, gait):
        radius = self.capsule.get_unscaled_capsule_radius()
        height = max(radius, gait.half_height or self.standing_height)
        delta = height - self.capsule.get_unscaled_capsule_half_height()
        position = self.pawn.get_actor_location()
        if delta > 0:
            top = position + V(0,0,height-delta-radius)
            hit = ue.SystemLibrary.sphere_trace_single(
                self.pawn.get_world(), top, top+V(0,0,2*delta), radius,
                ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [self.pawn],
                ue.DrawDebugTrace.NONE, True)
            if hit:
                return
        if delta:
            self.capsule.set_capsule_half_height(height, True)
            self.pawn.set_actor_location(position+V(0,0,delta),False,True)
        self.gait = gait

    def requested_gait(self,dt,held,pressed):
        if 'C' in pressed:
            self.c_time = 0.
        if self.c_time is not None:
            if 'C' not in held:
                self.stance = SNEAK if self.stance == WALK else WALK
                self.c_time = None
            else:
                self.c_time += dt
                if self.c_time >= .4 - 1e-9:
                    self.stance = CRAWL
                    self.c_time = None
        if self.stance == WALK and held & {'LeftShift','RightShift'}:
            return SPRINT
        return self.stance

    def locomotion(self, dt, held, pressed):
        if self.hidden or self.transition is not None:
            self.step_distance = 0.
            self.c_time = None
            return 0
        gait = self.requested_gait(dt,held,pressed)
        if gait != self.gait:
            self.change_stance(gait)
        gait = self.gait
        if self.movement.max_walk_speed != gait.speed:
            self.movement.max_walk_speed = gait.speed
        if self.eye_drop != gait.eye_drop or gait.half_height:
            shift = min(dt,.1)*430
            self.eye_drop += max(-shift,min(shift,gait.eye_drop-self.eye_drop))
            offset = self.standing_height-self.capsule.get_unscaled_capsule_half_height()
            self.view_mesh.set_relative_location(self.mesh_origin+V(0,0,offset-self.eye_drop),False,True)

        velocity = self.pawn.get_velocity()
        speed = math.hypot(velocity.x,velocity.y)
        if speed < 3 or not self.movement.is_moving_on_ground():
            self.step_distance = 0.
            return 0
        if self.step_distance <= 0:
            self.left_step = not self.left_step
            ue.GameplayStatics.play_sound2d(
                self.pawn.get_world(), self.cloth if gait == CRAWL else self.boot,
                volume_multiplier=gait.volume,pitch_multiplier=.95 if self.left_step else 1.04)
            self.step_distance = gait.stride
        self.step_distance -= speed*min(dt,.1)
        return gait.hearing_radius

    def set_lens(self, mode):
        previous = self.lenses[self.lens_mode]
        if previous:
            self.camera.remove_blendable(previous)
        if self.lenses[mode]:
            self.camera.add_or_update_blendable(self.lenses[mode],1.0)
        self.lens_mode = mode
        ue.log('Fisheye '+mode)

    def place(self,position,yaw):
        self.movement.stop_movement_immediately()
        self.stance = WALK
        self.c_time = None
        self.capsule.set_capsule_half_height(self.standing_height,True)
        self.gait = WALK
        self.eye_drop = 0.
        self.view_mesh.set_relative_location(self.mesh_origin,False,True)
        self.pawn.set_actor_location(position,False,True)
        self.player.set_control_rotation(ue.Rotator(yaw=yaw))


class Workshop(FirstPerson):
    def __init__(self, player, parts):
        super().__init__(player, parts)
        from breach import Breach
        self.breach = Breach(player, parts) if 'Bulkhead0' in parts else None
        self.doors = [parts['Door'+str(i)] for i in range(len(LOCKERS))]
        self.frames = {}
        self.shown = {}
        self.debug = DebugPanel(self)
        for name in ['Hide','Exit','FatalFace','FatalEnd']:
            self.frames[name] = ue.load_object(None,f'/Game/Hall/M_{name}.M_{name}')

    def overlay(self,actor,image):
        if self.shown.get(actor) != image:
            actor.set_actor_hidden_in_game(image is None)
            if image:
                actor.static_mesh_component.set_material(0,self.frames[image])
            self.shown[actor] = image

    def begin(self, locker, eye):
        if not self.hidden:
            self.locker = locker
            self.door = self.doors[LOCKERS.index(locker)]
            self.return_position = self.pawn.get_actor_location()
            self.return_rotation = self.player.get_control_rotation()
            self.seat = V(locker[0],locker[1],166-eye.z+self.return_position.z)
            self.player.set_ignore_move_input(True)
            self.movement.stop_movement_immediately()
            self.movement.disable_movement()
            self.pawn.set_actor_enable_collision(False)
        self.player.set_ignore_look_input(True)
        self.start_rotation = self.player.get_control_rotation()
        self.transition = 0.0

    def leave(self):
        self.pawn.set_actor_location(self.return_position,False,True)
        self.player.set_control_rotation(self.return_rotation)
        self.pawn.set_actor_enable_collision(True)
        self.movement.set_movement_mode(ue.MovementMode.MOVE_WALKING)
        self.player.set_ignore_move_input(False)
        self.hidden = False

    def animate(self, dt):
        self.transition = min(1.0, self.transition + dt/1.26)
        t = self.transition
        x,y,yaw = self.locker
        path = 1-t if self.hidden else t
        opening = smooth(path,.08,.36) - smooth(path,.72,1)
        self.door.set_actor_rotation(ue.Rotator(yaw=yaw+96*opening),False)

        # Align with the opening before crossing the sill.
        approach = V(x,y,self.return_position.z) + ue.MathLibrary.get_forward_vector(ue.Rotator(yaw=yaw))*126
        position = self.return_position + (approach-self.return_position)*smooth(path,0,.32)
        position += (self.seat-approach)*smooth(path,.32,.79)
        dip = math.sin(math.pi*smooth(path,.25,.85))
        position.z -= 10*dip
        self.pawn.set_actor_location(position,False,True)

        end = self.return_rotation if self.hidden else ue.Rotator(yaw=yaw)
        turn = smooth(t,.31,.94) if self.hidden else smooth(t,.42,.87)
        start = self.start_rotation
        delta = (end.yaw-start.yaw+180)%360-180
        # Take the opposite arc for the half-turn. Keep small corrections short
        # when the player has already turned toward the exit.
        if abs(delta) > 90:
            delta -= math.copysign(360, delta)
        pitch = start.pitch + ((end.pitch-start.pitch+180)%360-180)*turn
        self.player.set_control_rotation(ue.Rotator(yaw=start.yaw+delta*turn,pitch=pitch-6*dip))
        if t >= 1:
            self.transition = None
            self.player.set_ignore_look_input(False)
            if self.hidden:
                self.leave()
            else:
                self.hidden = True
            ue.log('STATION hidden=' + str(self.hidden))

    def die(self):
        self.open = False
        self.death = 0.
        self.player.set_ignore_move_input(True)
        self.player.set_ignore_look_input(True)
        self.movement.stop_movement_immediately()
        self.overlay(self.hint,None)
        self.menu.set_actor_relative_location(V(12,0,0),False,True)
        ue.GameplayStatics.play_sound2d(self.player.get_world(),self.fault,volume_multiplier=.78)
        ue.log('TYPE A caught player')

    def death_screen(self,dt):
        self.death += min(dt,.1)
        if self.death < .74:
            size=.398+.092*smooth(self.death,0,.24)
            shake=.3*math.sin(48*self.death)
            self.menu.set_actor_relative_location(V(12,shake,-8*size+shake*.6),False,True)
            image='FatalFace'
        else:
            size=.54
            self.menu.set_actor_relative_location(V(12,0,0),False,True)
            image='FatalEnd'
        self.menu.set_actor_scale3d(V(1,size,size))
        self.overlay(self.menu,image)
        return True

    def update(self,dt,eye,forward):
        held = {name for name,key in self.keys.items() if self.player.is_input_key_down(key)}
        pressed = held - self.previous
        self.previous = held
        retry = self.death is not None and self.death>=.74 and 'R' in pressed
        if self.death is not None:
            if not retry:
                return self.death_screen(dt)
            self.player.set_ignore_move_input(False)
            self.player.set_ignore_look_input(False)
            self.overlay(self.menu,None)
            self.debug.mode = None
            self.debug.target = None
            self.death=None
        if 'F1' in pressed and self.transition is None:
            self.open = not self.open
        action = self.debug.navigate(pressed) if self.open and pressed else None
        if action == 'noise':
            self.debug.noise = not self.debug.noise
        if action == 'vision':
            self.debug.vision = not self.debug.vision
        if action == 'fisheye':
            modes = tuple(self.lenses)
            self.set_lens(modes[(modes.index(self.lens_mode)+1) % len(modes)])
        if action == 'lighting':
            self.accent_lighting = not self.accent_lighting
            world = self.player.get_world()
            for light in ue.GameplayStatics.get_all_actors_of_class_with_tag(world,ue.SpotLight,'WorkshopAccent'):
                light.light_component.set_visibility(self.accent_lighting)
            ue.SystemLibrary.execute_console_command(world,f'r.VolumetricFog {int(self.accent_lighting)}')
        if action == 'lethal':
            self.lethal=not self.lethal
            ue.log('TYPE A lethal='+str(self.lethal))
        restart = retry or (action == 'restart' and self.breach is not None)
        if restart:
            if self.hidden:
                self.leave()
            self.place(V(-47,12,100),-99)
            self.player.set_control_rotation(ue.Rotator(yaw=-99,pitch=-6))
            self.open = False
            pressed.clear()
        noise_radius = self.locomotion(dt,held,pressed)
        if self.breach:
            self.breach.update(dt,eye,forward,restart or 'F2' in pressed,
                               self.hidden or self.transition is not None,noise_radius)

        if self.transition is not None:
            self.animate(dt)
            self.debug.draw(dt,eye,forward,0)
            return True
        target = target_locker(eye,forward)
        if not self.open:
            for key,percent in (('One',28),('Two',40),('Three',100)):
                if key in pressed:
                    ue.SystemLibrary.execute_console_command(self.player.get_world(),f'r.ScreenPercentage {percent}')
        if action in ('desk','locker','hall'):
            if self.hidden:
                self.leave()
            if action == 'desk':
                self.place(V(-47,12,100),3)
            elif action == 'hall':
                self.place(V(-500,160,100),90)
                self.open = False
            else:
                self.place(V(-478,0,100),180)
        if action == 'fast':
            self.fast = not self.fast
            self.pawn.custom_time_dilation = 2.0 if self.fast else 1.0
        if 'E' in pressed and (self.hidden or target):
            self.open = False
            self.begin(target,eye)
        if (self.breach and self.breach.pursuit.caught and self.lethal and not self.open
                and not self.hidden and self.transition is None):
            self.die()
            return self.death_screen(dt)
        hint = None
        if self.transition is None and not self.open and (self.hidden or target):
            hint = 'Exit' if self.hidden else 'Hide'
        self.debug.draw(dt,eye,forward,noise_radius)
        self.overlay(self.hint,hint)
        return self.open or self.hidden or self.transition is not None
