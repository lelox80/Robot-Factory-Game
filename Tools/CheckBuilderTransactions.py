"""Disposable fresh unattended editor process only. No level is saved.
Use /Game/FactoryBlockout -FactoryBuilderQA -unattended -ExecutePythonScript=<this file>
to exercise actual editor transactions, not the commandlet's transaction buffer.
"""
import unreal as u
import factory_builder as f

Q = u.SystemLibrary
args = Q.get_command_line().lower()
if not (Q.is_unattended() and '-factorybuilderqa' in args and '-executepythonscript=' in args):
    raise RuntimeError('Test requires a dedicated, unattended editor process')
system=u.get_editor_subsystem(u.UnrealEditorSubsystem)
world=system.get_editor_world()
assert world.get_path_name()=='/Game/FactoryBlockout.FactoryBlockout'
assert not u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor()
actors=f._actors()
hub=u.Vector(67500, 80500, 0)
f._ground_target=lambda:hub


def rooms():
    return [actor for actor in actors.get_all_level_actors()
            if isinstance(actor,u.FactoryRoom) and (actor.get_actor_location()-hub).length()<2500]


def check(n, kind, is_passable):
    existing=rooms()
    assert len(existing)==n, (n, 'rooms', len(existing))
    southmost=min(existing,key=lambda actor: actor.get_actor_location().x)
    assert southmost.get_editor_property('north')==kind
    crossing=Q.capsule_trace_single(world,hub+u.Vector(410,0,101),hub+u.Vector(780,0,101),
                                    40.,96.,u.TraceTypeQuery.ECC_VISIBILITY,False,[],u.DrawDebugTrace.NONE,True)
    assert (crossing is None)==is_passable, (n,kind,'door passage',crossing)
    u.log(f'BUILDER-TXN rooms={n} north={kind} passable={is_passable}')


assert not rooms()
master=f.run('room')
check(1,u.FactorySide.WALL,False)
new=f.run('attach_north')
check(2,u.FactorySide.DOOR,True)
Q.execute_console_command(world,'TRANSACTION UNDO')
check(1,u.FactorySide.WALL,False)
Q.execute_console_command(world,'TRANSACTION REDO')
check(2,u.FactorySide.DOOR,True)
actors.set_selected_level_actors([min(rooms(),key=lambda actor:actor.get_actor_location().x)])
f.run('wall_north')
check(2,u.FactorySide.WALL,False)
Q.execute_console_command(world,'TRANSACTION UNDO')
check(2,u.FactorySide.DOOR,True)
Q.execute_console_command(world,'TRANSACTION REDO')
check(2,u.FactorySide.WALL,False)
u.log('BUILDER-TXN PASSED')
