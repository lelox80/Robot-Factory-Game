"""Production Continues • line 03, Unreal Editor game and PIE."""
import math
import random
import traceback
import unreal as ue

V = ue.Vector
SPACING = 114
SCAN_Y = -96
FINDINGS = ('Full', 'Blind', 'Full', 'Cut')


def hit_test(eye, forward):
    # Project the centre ray onto the 64 x 50 cm glass. Match the CRT artwork.
    if forward.x <= 0 or eye.x >= 91:
        return None
    distance = (91 - eye.x) / forward.x
    if distance > 180:
        return None
    point = eye + forward * distance
    x = (point.y - 28) * 8 + 256
    y = (145 - point.z) * 8 + 200
    if 28 <= x <= 484:
        if abs(y - 207) <= 45:
            return 'Accept'
        if abs(y - 319) <= 45:
            return 'Reject'
    return None


class Station:
    def __init__(self, player):
        self.player = player
        self.world = player.get_world()
        parts = {}
        for actor in ue.GameplayStatics.get_all_actors_of_class(self.world, ue.StaticMeshActor):
            for tag in actor.get_editor_property('tags'):
                if str(tag).startswith('QC_'):
                    parts[str(tag)[3:]] = actor
        self.heads = [parts['Head' + str(i)] for i in range(9)]
        self.workshop = None
        if 'Menu' in parts:
            from workshop import Workshop
            self.workshop = Workshop(player,parts)
        self.beam = parts['Beam']
        self.aim = parts['Aim']
        pawn = ue.GameplayStatics.get_player_pawn(self.world,0)
        camera = pawn.get_component_by_class(ue.CameraComponent)
        snap = ue.AttachmentRule.SNAP_TO_TARGET
        self.aim.attach_to_component(camera,'None',snap,snap,ue.AttachmentRule.KEEP_WORLD,False)
        self.aim.set_actor_relative_location(V(22,0,0),False,True)
        self.monitors = {name: parts[name].static_mesh_component for name in ('Terminal','Xray')}
        self.images = {}
        for name in ('Wait','Accept','Reject','Travel','Scan','Good','Bad','Blank','Full','Blind','Cut'):
            self.images[name] = ue.load_object(None, '/Game/Line/M_' + name + '.M_' + name)
        self.shown = {}
        self.button = ue.Key()
        self.button.import_text('LeftMouseButton')
        self.pressed = False
        self.count = 0
        self.finding = 'Full'
        self.phase = 'Travel'
        self.elapsed = 0
        self.show('Xray','Blank')
        self.show('Terminal','Travel')
        ue.log('STATION ready ' + repr(self.button.export_text()) + str(self.button) + str(ue.InputLibrary.key_get_display_name(self.button)))

    def show(self, monitor, frame):
        if self.shown.get(monitor) != frame:
            self.monitors[monitor].set_material(0,self.images[frame])
            self.shown[monitor] = frame

    def change(self, phase):
        self.phase = phase
        self.elapsed = 0
        self.show('Terminal',phase)
        self.beam.set_actor_hidden_in_game(phase != 'Scan')
        ue.log(f'STATION {phase} unit={self.count} finding={self.finding}')

    def move(self, progress):
        offset = (self.count - 1 + progress) * SPACING
        for index, head in enumerate(self.heads):
            y = ((index * SPACING + offset + SCAN_Y + 513) % 1026) - 513
            head.set_actor_location(V(200,y,96),False,True)

    def update(self, dt):
        camera = ue.GameplayStatics.get_player_camera_manager(self.world,0)
        eye = camera.get_camera_location()
        forward = ue.MathLibrary.get_forward_vector(camera.get_camera_rotation())
        blocked = self.workshop and self.workshop.update(dt,eye,forward)
        self.aim.set_actor_hidden_in_game(bool(blocked))
        hover = None if blocked else hit_test(eye,forward)
        down = self.player.is_input_key_down(self.button)
        click = down and not self.pressed
        self.pressed = down
        self.elapsed += min(dt,.1)
        if self.phase == 'Travel':
            progress = min(1,self.elapsed / 2.1)
            self.move(progress)
            if progress >= 1:
                self.change('Scan')
        elif self.phase == 'Scan':
            progress = min(1,self.elapsed / 1.6)
            self.beam.set_actor_location(V(127,SCAN_Y,160 - 50 * progress),False,True)
            if progress >= 1:
                self.show('Xray',self.finding)
                self.change('Wait')
        elif self.phase == 'Wait':
            self.show('Terminal',hover or 'Wait')
            if hover and click:
                correct = (hover == 'Accept') == (self.finding == 'Full')
                self.change('Good' if correct else 'Bad')
        elif self.elapsed >= 1.5:
            self.count += 1
            self.finding = FINDINGS[self.count] if self.count < len(FINDINGS) else random.choice(FINDINGS)
            self.show('Xray','Blank')
            self.change('Travel')


station = None
retry = 0
def tick(dt):
    global station, retry
    try:
        if station is not None and (not ue.SystemLibrary.is_valid(station.player) or not station.player.get_world()):
            station = None
        if station is None:
            retry -= dt
            if retry > 0:
                return
            retry = .4
            for player in ue.ObjectIterator(ue.PlayerController):
                world = player.get_world()
                if world and world.get_name().endswith(('Line03','Workshop','THALOS')) and ue.GameplayStatics.get_player_pawn(world,0):
                    if world.get_name().endswith('THALOS'):
                        from arrival import Arrival
                        station = Arrival(player)
                    else:
                        station = Station(player)
                    break
        if station is not None:
            station.update(dt)
    except Exception:
        ue.log_error('STATION ' + traceback.format_exc())
        ue.unregister_slate_post_tick_callback(callback)


callback = ue.register_slate_post_tick_callback(tick)
