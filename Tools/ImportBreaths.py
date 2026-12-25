"""Import the Worker exertion sounds without loading or saving a level."""

from pathlib import Path

import unreal as ue

source = Path(__file__).resolve().parents[1] / "AssetKits" / "Worker"
destination = "/Game/Kits/Worker"
for index in range(4):
    name = f"A_Breath{index}"
    task = ue.AssetImportTask()
    task.filename = str(source / f"{name}.wav")
    task.destination_path = destination
    task.replace_existing = True
    task.automated = True
    task.save = True
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = ue.EditorAssetLibrary.load_asset(f"{destination}/{name}")
    assert isinstance(wave, ue.SoundWave) and task.imported_object_paths
    ue.log(f"Worker audio ready {name}")
