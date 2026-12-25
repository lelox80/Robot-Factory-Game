"""Refresh only the prepared maps and UV order on existing Weathered parents."""
from pathlib import Path
import runpy
import sys
import unreal as u
root=Path(__file__).resolve().parents[1]
assert (root/'ProductionContinues'/'ProductionContinues.uproject').is_file()
assert Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parent==root
assert '-texturesonly' in u.SystemLibrary.get_command_line().lower()
runpy.run_path(str(root/'Tools'/'LookImport.py'))
sys.path.insert(0,str(root/'AssetKits'/'Weathered'))
import kit_material as kit
paths=['/Game/Kits/Weathered/M_Weathered','/Game/Kits/ServiceAccess/M_Night']
paths+=['/Game/Arrival/Works/M_'+key for key in ['Yard','Paint','Water','Paving']]
for path in paths:
    mat=u.EditorAssetLibrary.load_asset(path)
    assert mat,path
    kit.install(mat)
    assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
u.log('MIX READY '+str(len(paths)))
