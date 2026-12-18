import math
import unreal as ue

V = ue.Vector
LOCKERS = [(-647, y, 0) for y in range(-315,316,105)]
LOCKERS.extend((x,343,-90) for x in (-350,-256,-162))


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


class Workshop:
    def __init__(self, player, parts):
        self.player = player
        from breach import Breach
        self.breach = Breach(player, parts) if 'Bulkhead0' in parts else None
        self.pawn = ue.GameplayStatics.get_player_pawn(player.get_world(),0)
        self.movement = self.pawn.get_component_by_class(ue.CharacterMovementComponent)
        self.transition = None
        self.doors = [parts['Door'+str(i)] for i in range(len(LOCKERS))]
        self.hidden = False
        self.open = False
        self.fast = False
        self.lethal = True
        self.death = None
        self.fault = ue.load_object(None,'/Game/Hall/A_Fault.A_Fault')
        self.keys = {}
        self.previous = set()
        for name in ('E','F1','F2','One','Two','Three','Four','Five','Six','Seven','R'):
            key = ue.Key()
            key.import_text(name)
            self.keys[name] = key
        self.menu = parts['Menu']
        self.hint = parts['Hint']
        self.menu.set_actor_scale3d(V(1,.32,.32))
        self.hint.set_actor_scale3d(V(1,.081,.020))
        camera = self.pawn.get_component_by_class(ue.CameraComponent)
        self.camera = camera
        self.lens = ue.load_object(None,'/Game/Lens/M_Fisheye.M_Fisheye')
        self.fisheye = False
        self.set_lens(True)
        snap = ue.AttachmentRule.SNAP_TO_TARGET
        for actor, height in ((self.menu,0), (self.hint,-6)):
            actor.attach_to_component(camera,'None',snap,snap,ue.AttachmentRule.KEEP_WORLD,False)
            actor.set_actor_relative_location(V(19,0,height),False,True)
        self.frames = {}
        self.shown = {}
        screens = ['Lens'+format(i,'04b') for i in range(16)]
        for name in screens+['Hide','Exit','FatalFace','FatalEnd']:
            folder = 'Lens' if name in screens else 'Hall'
            self.frames[name] = ue.load_object(None,f'/Game/{folder}/M_{name}.M_{name}')

    def set_lens(self, enabled):
        if enabled:
            self.camera.add_or_update_blendable(self.lens,1.0)
        else:
            self.camera.remove_blendable(self.lens)
        self.fisheye = enabled
        ue.log('Fisheye '+str(enabled))

    def overlay(self,actor,image):
        if self.shown.get(actor) != image:
            actor.set_actor_hidden_in_game(image is None)
            if image:
                actor.static_mesh_component.set_material(0,self.frames[image])
            self.shown[actor] = image

    def place(self,position,yaw):
        self.movement.stop_movement_immediately()
        self.pawn.set_actor_location(position,False,True)
        self.player.set_control_rotation(ue.Rotator(yaw=yaw))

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
            self.menu.set_actor_relative_location(V(19,0,0),False,True)
            self.menu.set_actor_scale3d(V(1,.32,.32))
            self.death=None
        if self.open and 'Seven' in pressed:
            self.set_lens(not self.fisheye)
        if self.open and 'Five' in pressed:
            self.lethal=not self.lethal
            ue.log('TYPE A lethal='+str(self.lethal))
        restart = retry or (self.open and 'Four' in pressed and self.transition is None and self.breach is not None)
        if restart:
            if self.hidden:
                self.leave()
            self.place(V(-47,12,100),-99)
            self.player.set_control_rotation(ue.Rotator(yaw=-99,pitch=-6))
            self.open = False
            pressed.clear()
        if self.breach:
            self.breach.update(dt,eye,forward,restart or 'F2' in pressed,
                               self.hidden or self.transition is not None)

        if self.transition is not None:
            self.animate(dt)
            return True
        target = target_locker(eye,forward)
        if 'F1' in pressed:
            self.open = not self.open
        if not self.open:
            for key,percent in (('One',28),('Two',40),('Three',100)):
                if key in pressed:
                    ue.SystemLibrary.execute_console_command(self.player.get_world(),f'r.ScreenPercentage {percent}')
        if self.open and ('One' in pressed or 'Two' in pressed or 'Six' in pressed):
            if self.hidden:
                self.leave()
            if 'One' in pressed:
                self.place(V(-47,12,100),3)
            elif 'Six' in pressed:
                self.place(V(-500,160,100),90)
                self.open = False
            else:
                self.place(V(-478,0,100),180)
        if self.open and 'Three' in pressed:
            self.fast = not self.fast
            self.pawn.set_editor_property('custom_time_dilation',2.0 if self.fast else 1.0)
        if 'E' in pressed and (self.hidden or target):
            self.open = False
            self.begin(target,eye)
        if (self.breach and self.breach.pursuit.caught and self.lethal and not self.open
                and not self.hidden and self.transition is None):
            self.die()
            return self.death_screen(dt)
        menu = f'Lens{int(self.hidden)}{int(self.fast)}{int(self.lethal)}{int(self.fisheye)}' if self.open else None
        hint = None
        if self.transition is None and not self.open and (self.hidden or target):
            hint = 'Exit' if self.hidden else 'Hide'
        self.overlay(self.menu,menu)
        self.overlay(self.hint,hint)
        return self.open or self.hidden or self.transition is not None
