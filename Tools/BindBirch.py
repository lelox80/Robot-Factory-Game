"""Remove obsolete yard metal overrides from placed birches, keeping the mesh default."""
from pathlib import Path
import unreal as u

assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == Path(__file__).resolve().parents[1]
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/THALOS')
wp = u.WorldPartitionBlueprintLibrary
wp.load_actors([d.guid for d in wp.get_actor_descs()])
mesh = u.EditorAssetLibrary.load_asset('/Game/Arrival/Works/Birch')
mat = u.EditorAssetLibrary.load_asset('/Game/Kits/Birch/M_Birch')
old = u.EditorAssetLibrary.load_asset('/Game/Kits/Storm/MI_Storm_Yard')
assert mesh and mat and old and mesh.get_material(0) == mat
assert mat.get_editor_property('blend_mode') == u.BlendMode.BLEND_MASKED
assert mat.get_editor_property('two_sided')
trees = [a for a in actors.get_all_level_actors()
         if isinstance(a,u.StaticMeshActor) and a.static_mesh_component.get_editor_property('static_mesh') == mesh]
assert trees


def packages():
    saving = u.EditorLoadingAndSavingUtils
    return {p.get_name():p for p in list(saving.get_dirty_content_packages()) + list(saving.get_dirty_map_packages())
            if '/__ExternalActors__/THALOS/' in p.get_name()}


initial = packages()
changed = 0
for actor in trees:
    comp = actor.static_mesh_component
    if comp.get_material(0) != old:
        continue
    actor.modify()
    comp.modify()
    comp.set_material(0,None)
    assert comp.get_material(0) == mat
    changed += 1
dirty = [p for k,p in packages().items() if k not in initial]
assert len(dirty) == changed,(changed,len(dirty))
if dirty:
    assert u.EditorLoadingAndSavingUtils.save_packages(dirty, False)
bound = sum(a.static_mesh_component.get_material(0) == mat for a in trees)
assert bound > 0
u.log('BIRCH BIND READY changed=%d bound=%d total=%d' % (changed,bound,len(trees)))
