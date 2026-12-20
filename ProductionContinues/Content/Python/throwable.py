"""One reusable carryable with a swept ballistic preview and a recoverable spawn."""
import unreal as ue

V = ue.Vector
STEP = 1 / 35
SPEED = 1100.
GRAVITY = V(0, 0, -980)


class Throwable:
    def __init__(self, game, actor, markers):
        self.game = game
        self.actor = actor
        self.spawn = actor.get_actor_location()
        self.scale = actor.get_actor_scale3d()
        self.markers = markers
        self.visible = 0
        self.reset()

    def preview(self, points):
        count = min(len(points), len(self.markers))
        for i in range(count):
            marker = self.markers[i]
            # Keep the actual impact point visible even for long throws.
            index = round((i+1)*len(points)/count)-1
            marker.set_actor_location(points[index], False, True)
            size = .064 if i == count - 1 else .024
            marker.set_actor_scale3d(V(size, size, size))
            if i >= self.visible:
                marker.set_actor_hidden_in_game(False)
        for i in range(count, self.visible):
            self.markers[i].set_actor_hidden_in_game(True)
        self.visible = count

    def reset(self):
        self.preview([])
        self.held = False
        self.flight = None
        self.recover = None
        self.actor.set_actor_hidden_in_game(False)
        self.actor.set_actor_scale3d(self.scale)
        self.actor.set_actor_location_and_rotation(self.spawn, ue.Rotator(), False, True)

    def trace(self, start, end):
        hit = ue.SystemLibrary.sphere_trace_single(
            self.game.world, start, end, 6., ue.TraceTypeQuery.TRACE_TYPE_QUERY1,
            False, [self.game.pawn, self.actor], ue.DrawDebugTrace.NONE, True)
        if hit:
            # HitResult.Location is the centre of the swept sphere at contact.
            return hit.to_tuple()[4]
        return None

    def trajectory(self, eye, hand, forward):
        first = self.trace(eye, hand)
        if first is not None:
            return [eye, first]
        path = [hand]
        for i in range(1, 96):
            t = STEP * i
            point = hand + forward * (SPEED*t) + GRAVITY * (.5*t*t)
            contact = self.trace(path[-1], point)
            path.append(contact if contact is not None else point)
            if contact is not None:
                break
        return path

    def pickup(self, eye, forward, use):
        offset = self.spawn - eye
        if offset.length() > 221 or offset.dot(forward) < .953*offset.length():
            return None
        if use:
            self.held = True
            self.game.sound('Impact', .22)
            self.actor.set_actor_scale3d(self.scale * .56)
        return 'E'

    def fly(self, dt, on_hit):
        self.progress = min(self.progress + dt/STEP, len(self.flight)-1)
        index = min(int(self.progress), len(self.flight)-2)
        a, b = self.flight[index:index+2]
        point = a + (b-a)*(self.progress-index)
        spin = self.progress*17
        self.actor.set_actor_location_and_rotation(
            point, ue.Rotator(pitch=spin, yaw=spin*.43), False, True)
        if self.progress >= len(self.flight)-1:
            self.flight = None
            self.game.sound('Impact')
            if on_hit(point):
                self.actor.set_actor_hidden_in_game(True)
            else:
                self.recover = self.game.time + .75

    def update(self, dt, eye, forward, rotation, held, pressed, on_hit):
        if self.flight:
            self.fly(dt, on_hit)
            return None
        if self.recover is not None:
            if self.game.time >= self.recover:
                self.reset()
            return None
        if not self.held:
            return self.pickup(eye, forward, 'E' in pressed)
        aiming = 'RightMouseButton' in held
        right = ue.MathLibrary.get_right_vector(rotation)
        up = ue.MathLibrary.get_up_vector(rotation)
        hand = eye + forward*43 + right*(10 if aiming else 19) - up*(12 if aiming else 14)
        self.actor.set_actor_location_and_rotation(hand, rotation, False, True)
        path = self.trajectory(eye, hand, forward) if aiming else []
        if aiming and 'LeftMouseButton' in pressed:
            self.flight = path
            self.progress = 0.
            self.held = False
            self.actor.set_actor_scale3d(self.scale * .82)
            self.game.sound('Cast')
            self.preview([])
            return None
        self.preview(path[1:])
        if self.game.open:
            return None
        return 'LMT' if aiming else 'RMT'
