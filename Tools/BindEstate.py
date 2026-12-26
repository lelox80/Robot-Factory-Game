"""Refresh only the parked car's slot override after running EstateImport.py."""
from pathlib import Path
import unreal as u

assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent == Path(__file__).resolve().parents[1]
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/THALOS')
wp = u.WorldPartitionBlueprintLibrary
wp.load_actors([d.guid for d in wp.get_actor_descs()])
mesh = u.EditorAssetLibrary.load_asset('/Game/Arrival/Works/Car')
mat = u.EditorAssetLibrary.load_asset('/Game/Kits/Estate/M_Estate')
assert mesh and mat and mesh.get_material(0) == mat
cars = [a for a in actors.get_all_level_actors()
        if isinstance(a,u.StaticMeshActor) and a.static_mesh_component.get_editor_property('static_mesh') == mesh]
assert len(cars) == 1
car = cars[0]
comp = car.static_mesh_component
assert car.get_actor_label() == 'T03_Car'
u.log('ESTATE ACTOR ' + str((car.get_actor_transform(), comp.get_collision_profile_name(), comp.get_material(0))))
if comp.get_material(0) != mat:
    assert comp.get_material(0).get_name() == 'MI_Storm_Paint'
    car.modify()
    comp.modify()
    comp.set_material(0,mat)
    dirty = [package for package in u.EditorLoadingAndSavingUtils.get_dirty_content_packages()
             if '/__ExternalActors__/THALOS/' in package.get_name()]
    dirty += [package for package in u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
              if '/__ExternalActors__/THALOS/' in package.get_name() and package not in dirty]
    u.log('ESTATE DIRTY ' + str([p.get_name() for p in dirty]))
    assert len(dirty) == 1
    assert u.EditorLoadingAndSavingUtils.save_packages(dirty, False)
assert comp.get_material(0) == mat
u.log('ESTATE ACTOR READY')
