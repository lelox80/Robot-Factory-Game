"""Disposable fresh unattended editor process only. No level is saved.
Use /Game/FactoryBlockout -FactoryBuilderQA -unattended -ExecutePythonScript=<this file>
to exercise actual editor duplication and collision.
"""
import unreal as u

V = u.Vector
Q = u.SystemLibrary
Ed = u.get_editor_subsystem(u.EditorActorSubsystem)
Levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
Editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
Side = u.FactorySide
start = V(32800, 32800, 12000)
created = []
failures = []
total = 0


def check(condition, text):
    global total
    total += 1
    if not condition:
        failures.append(text)
        u.log_warning('BUILDER-QA FAILED ' + text)


def mark(section):
    u.log('BUILDER-QA ' + str(section) + ' checks=' + str(total) + ' failed=' + str(len(failures)))


def prop(actor, key):
    return actor.get_editor_property(key)


def edit(actor, **fields):
    for key, value in fields.items():
        actor.set_editor_property(key, value)


def spawn(cls, x, y, yaw=0):
    actor = Ed.spawn_actor_from_class(cls, start + V(x, y, 0), u.Rotator(yaw=yaw), True)
    if not actor:
        raise RuntimeError('QA could not create ' + cls.__name__)
    created.append(actor)
    return actor


def at(x, y, z):
    return start + V(x, y, z)


def trace(a, b, player=False):
    query = (u.TraceTypeQuery.ECC_VISIBILITY, False, [], u.DrawDebugTrace.NONE, True)
    if player:
        return Q.capsule_trace_single(world, a, b, 40., 96., *query)
    return Q.line_trace_single(world, a, b, *query)


def cross(a, b, blocked, label, player=True):
    h = trace(a, b, player)
    check((h is not None) == blocked, label)


def floor(x, y, z, label, delta=0.6):
    h = trace(at(x, y, z+70), at(x, y, z-30))
    actual = h.to_tuple()[4].z-start.z if h is not None else None
    check(actual is not None and abs(actual-z)<delta, f'{label} expected z={z} got {actual}')


def visual_count(actor):
    pieces = actor.get_components_by_class(u.StaticMeshComponent)
    check(bool(pieces), actor.get_actor_label() + ' has visible meshes')
    check(all(a.static_mesh is not None for a in pieces), actor.get_actor_label() + ' mesh references')
    blocked = [p for p in actor.get_components_by_class(u.PrimitiveComponent)
               if p.is_query_collision_enabled() and
               p.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN) == u.CollisionResponseType.ECR_BLOCK]
    expected = not isinstance(actor,u.FactoryPlaceholder) or prop(actor, 'solid')
    check(bool(blocked)==expected, actor.get_actor_label() + ' expected Pawn response')
    return len(pieces), len(blocked)


def template():
    actors = Ed.get_all_level_actors()
    check(sum(isinstance(a, u.PlayerStart) for a in actors)>=1,'template player start')
    for tag in ('Kit_Aim','Kit_Hint','Kit_Menu'):
        check(sum(str(t)==tag for a in actors for t in a.tags)==1, 'unique '+tag)
    for cls in (u.FactoryRoom, u.FactoryPlaceholder, u.FactoryStair, u.FactoryWalkway):
        examples = [a for a in actors if isinstance(a, cls)]
        check(bool(examples), 'template class ' + cls.__name__)
        for a in examples:
            visual_count(a)
    ids = [str(prop(a,'asset_id')).strip() for a in actors if isinstance(a, u.FactoryPlaceholder)]
    check(len(set(ids))==len(ids) and all(ids), 'template unique nonempty placeholder IDs')
    cross(V(880,600,101),V(1420,600,101),False,'saved template doorway')
    cross(V(1030,350,101),V(1400,350,101),True,'saved template solid section')
    cross(V(2100,1020,101),V(2100,1460,101),False,'saved template shared gate')
    cross(V(2100,600,425),V(2650,600,425),False,'saved template landing reaches corner')
    cross(V(2650,600,425),V(2650,945,425),False,'saved template corner exit')
    cross(V(2650,860,364),V(2650,860,280),True,'saved template corner deck')
    sample = next(a for a in actors if isinstance(a,u.FactoryPlaceholder))
    mark('Saved template before duplication')
    duplicate = Ed.duplicate_actor(sample,world,V(0,0,5000))
    check(duplicate is not None, 'duplicate placeholder')
    if duplicate is not None:
        created.append(duplicate)
        key = prop(duplicate,'asset_id').strip()
        check(key and key not in ids, 'duplicate has unique ID immediately after paste')
        check(prop(duplicate,'design_notes')==prop(sample,'design_notes'), 'copied design notes')
        edit(duplicate,size=V(155,205,100))
        check(prop(duplicate,'asset_id')==key, 'duplicate ID stable after resizing')
    mark('Saved template')


def rooms():
    first = spawn(u.FactoryRoom, 0, 0)
    second = spawn(u.FactoryRoom, 1200, 0)
    edit(first, north=Side.WALL)
    edit(second, south=Side.WALL)
    def through(y, blocked, label):
        cross(at(1030, y, 101), at(1370, y, 101), blocked, label)
    floor(500,500,0,'room floor')
    through(600, True, 'closed boundary')
    edit(first, north=Side.DOOR)
    through(600, True, 'one side still closed')
    edit(second, south=Side.DOOR)
    through(600, False, 'doors aligned')
    through(500, True, 'jamb catches capsule')
    through(700, True, 'opposite jamb catches capsule')
    for x in (1180,1199,1201,1220):
        floor(x,600,0, 'floor seam at ' + str(x))
    cross(at(1040,600,258),at(1380,600,258),True,'door header',False)
    original = visual_count(first)
    edit(first, north_offset=250.)
    through(600, True, 'mismatched opening blocks')
    edit(second, south_offset=250.)
    through(850, False, 'shifted matching openings')
    edit(first, north=Side.WINDOW)
    through(850, True, 'window sill blocks passage')
    edit(first, north=Side.OPEN)
    edit(second, south=Side.OPEN)
    through(325, False, 'remove boundary')
    edit(first, north=Side.DOOR, north_offset=0.)
    edit(second, south=Side.DOOR,south_offset=0.)
    for i in range(3):
        edit(first, size=V(800, 900, 400))
        floor(770, 450, 0, 'smaller room floor')
        cross(at(990,350,55),at(990,350,-20),False,'old floor removed',False)
        cross(at(660,450,100),at(940,450,100),False,'resized doorway recentered')
        cross(at(660,230,100),at(940,230,100),True,'resized wall moved')
        edit(first,size=V(1200,1200,600))
        through(600,False,'restore matched doors')
        check(visual_count(first)==original,'rebuild without component leak')
    turned = spawn(u.FactoryRoom, 0, 4000, 90)
    edit(turned, east=Side.DOOR, east_offset=200.)
    cross(at(-1030,4800,101),at(-1370,4800,101),False,'rotated east door')
    cross(at(-1030,4600,101),at(-1370,4600,101),True,'rotated east wall')
    edit(turned, east=Side.GATE, east_offset=0.)
    cross(at(-1030,4600,101),at(-1370,4600,101),False,'rotated gate')
    edit(turned, east=Side.OPEN)
    cross(at(-1030,4260,101),at(-1370,4260,101),False,'rotated open side')
    edit(first,ceiling=True)
    cross(at(500,500,500),at(500,500,670),True,'add ceiling',False)
    edit(first,ceiling=False)
    cross(at(500,500,500),at(500,500,670),False,'remove ceiling',False)
    edit(first,size=V(-20,25,-35))
    size=prop(first,'size')
    check(size.x>=400 and size.y>=400 and size.z>=300,'negative dragged room clamped')
    floor(250,250,0,'minimum room floor')
    mark('Paired, resized and rotated rooms')


def stairs():
    stair = spawn(u.FactoryStair,4000,0)
    count = visual_count(stair)
    for step in range(18):
        floor(4015+step*30,0,(step+1)*18,'stair tread '+str(step+1))
    floor(4600,0,324,'default landing')
    edit(stair, landing=False)
    cross(at(4600,0,360),at(4600,0,260),False,'landing removed',False)
    edit(stair, step_count=9)
    floor(4255,0,162,'nine-step top')
    cross(at(4510,0,360),at(4510,0,0),False,'old stair geometry removed',False)
    edit(stair, step_count=18, landing=True)
    check(visual_count(stair)==count, 'stair restore component count')
    floor(4525,0,324,'stair restore')
    mark('Stairs')


def walkway():
    walk = spawn(u.FactoryWalkway,6000,0)
    visual_count(walk)
    line = walk.get_component_by_class(u.SplineComponent)
    check(line is not None and line.get_number_of_spline_points()>=2,'editable spline')
    for i in (15,199,201,399,401,580):
        floor(6000+i,0,0,'walkway surface '+str(i))
    cross(at(6025,0,101),at(6580,0,101),False,'walkway clear center')
    for y in (-235,235):
        cross(at(6280,0,101),at(6280,y,101),True,'rail blocks side '+str(y))
    edit(walk,left_rail=False,right_rail=False)
    for y in (-235,235):
        cross(at(6280,0,101),at(6280,y,101),False,'rail toggle '+str(y))
    edit(walk,width=350.)
    floor(6110,155,0,'wider deck')
    edit(walk,width=200.)
    cross(at(6110,155,100),at(6110,155,-35),False,'resize removes old deck',False)
    line.set_spline_points([V(0,0,0),V(600,0,0),V(600,600,0)],u.SplineCoordinateSpace.LOCAL, True)
    line.set_override_construction_script(True)
    edit(walk,left_rail=True,right_rail=True)
    line = walk.get_component_by_class(u.SplineComponent)
    check(line.get_number_of_spline_points()==3,'editor-authored spline survives rebuild')
    for y in (10,120,350,565):
        floor(6600,y,0,'L-shaped spline y='+str(y))
    cross(at(6300,0,101),at(6600,0,101),False,'rail leaves route into corner')
    cross(at(6600,0,101),at(6600,330,101),False,'rail leaves route out of corner')
    cross(at(6600,330,101),at(6750,330,101),True,'new side rail blocks exit')
    mark('Walkway')


def placeholders():
    obj = spawn(u.FactoryPlaceholder,8000,0)
    obj2 = spawn(u.FactoryPlaceholder,8500,0)
    id1, id2 = [str(prop(p,'asset_id')).strip() for p in (obj,obj2)]
    check(id1 and id2 and id1 != id2,'per-instance placeholder identifiers')
    original = obj.get_actor_location()
    edit(obj, size=V(240,150,180),design_notes='QA press with operator side')
    count = visual_count(obj)
    floor(8000,0,180,'placeholder extent top')
    cross(at(7820,0,45),at(8000,0,45),True,'solid placeholder',False)
    cross(at(7820,100,45),at(8000,100,45),False,'outside placeholder extent',False)
    mesh=u.load_asset('/Game/Kits/Architecture01/Crate')
    if mesh is None:
        raise AssertionError('Architecture01/Crate missing')
    edit(obj, replacement=mesh)
    check(any(c.static_mesh==mesh for c in obj.get_components_by_class(u.StaticMeshComponent)),'replacement applied')
    check((obj.get_actor_location()-original).length()<.01,'replacement keeps location')
    edit(obj, replacement=None)
    check(prop(obj,'asset_id')==id1 and prop(obj,'design_notes')=='QA press with operator side','placeholder metadata survives swap')
    check(visual_count(obj)==count,'restore proxy component count')
    floor(8000,0,180,'restored proxy bounds')
    edit(obj,solid=False)
    cross(at(7820,0,101),at(8180,0,101),False,'non-solid proxy')
    visual_count(obj)
    edit(obj,solid=True)
    cross(at(7820,0,101),at(8180,0,101),True,'restored solid proxy')
    mark('Placeholder swap')


args = Q.get_command_line().lower()
if not (Q.is_unattended() and '-factorybuilderqa' in args and '-executepythonscript=' in args):
    raise RuntimeError('Test requires a dedicated, unattended editor process')
world = Editor.get_editor_world()
assert world.get_path_name()=='/Game/FactoryBlockout.FactoryBlockout'
assert not Levels.is_in_play_in_editor()
try:
    template()
    rooms()
    stairs()
    walkway()
    placeholders()
finally:
    for actor in reversed(created):
        Ed.destroy_actor(actor)
if failures:
    raise AssertionError(f'BUILDER-QA {len(failures)} failures in {total} checks. ' + ' | '.join(failures[:6]))
u.log(f'BUILDER-QA PASSED {total}')
