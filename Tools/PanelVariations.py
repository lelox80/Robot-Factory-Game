"""Install the shared Weathered UV pass in the isolated Unreal project."""
from pathlib import Path
import sys
import unreal as u
root=Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent==root
sys.path.insert(0,str(root/'AssetKits'/'Weathered'))
import kit_material as kit

assets=u.EditorAssetLibrary
service='/Game/Kits/ServiceAccess/M_Night'
master='/Game/Kits/Weathered/M_Weathered'
if not assets.does_asset_exist(master):
    assert assets.duplicate_asset(service,master)
paths=[master,service]+['/Game/Arrival/Works/M_'+m for m in ['Yard','Paint','Water','Paving']]
for path in paths:
    material=assets.load_asset(path)
    kit.install(material)
    assert assets.save_loaded_asset(material,False)
master_asset=assets.load_asset(master)
channels=(u.MaterialProperty.MP_BASE_COLOR,u.MaterialProperty.MP_METALLIC,u.MaterialProperty.MP_NORMAL)
samples=[u.MaterialEditingLibrary.get_material_property_input_node(master_asset,x) for x in channels]
sources=[s.get_editor_property('texture').get_path_name() for s in samples]
assert all(x.startswith('/Game/Kits/Weathered/') for x in sources),sources
u.log('WEATHERED TEXTURES '+str(sources))
for name,amount in [('Outside',.0384),('Inside',.021)]:
    path='/Game/Kits/Weathered'
    label='MI_Weathered_'+name
    instance=assets.load_asset(path+'/'+label) if assets.does_asset_exist(path+'/'+label) else u.AssetToolsHelpers.get_asset_tools().create_asset(label,path,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    u.MaterialEditingLibrary.set_material_instance_parent(instance,master_asset)
    assert u.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(instance,'Ambient tint',amount)
    u.MaterialEditingLibrary.update_material_instance(instance)
    assert assets.save_loaded_asset(instance,False)

# One-time migration of this copied map from the previous data layout.
# New static placements work without running this migration.
if '-migraterain' in u.SystemLibrary.get_command_line().lower():
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level('/Game/THALOS')
    wp=u.WorldPartitionBlueprintLibrary
    wp.load_actors([d.guid for d in wp.get_actor_descs()])
    pool=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    result=kit.prepare_mobility(pool,paths,reset_static=True)
    u.log('WEATHERED MIGRATED '+str(result))
    assert levels.save_current_level()
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
u.log('VARIATIONS READY '+str(len(paths)))
