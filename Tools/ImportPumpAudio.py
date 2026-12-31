"""Import optional private Workshop WAVs. Run with -run=pythonscript, then -VerifyPumpAudio."""
import os
from pathlib import Path
import wave
import unreal as ue

KIT = {
    'Gasp': 1.85, 'Inhale': 2., 'Breath': 1.26, 'Dive': 2., 'Wade': 1.17,
    'Stroke': .88, 'Pull': 1.06, 'Depth': 7.5, 'Heart': .47, 'Drain': 1.03, 'Grip': .91
}


def run():
    verify = '-verifypumpaudio' in ue.SystemLibrary.get_command_line().lower()
    library = ue.EditorAssetLibrary
    destination = '/Game/Kits/PumpAudio'
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    if project != Path(__file__).resolve().parents[1] / 'ProductionContinues':
        raise RuntimeError('Run in the current checkout')
    for key, duration in KIT.items():
        name = 'A_' + key
        path = destination + '/' + name
        if not verify:
            src = Path(os.environ['PUMP_SOUND_SOURCE']) / (name + '.wav')
            with wave.open(str(src), 'rb') as f:
                if (f.getnchannels(), f.getframerate(), f.getsampwidth(), f.getnframes()) != (1, 48000, 2, round(48000 * duration)):
                    raise RuntimeError(name)
            task = ue.AssetImportTask()
            task.filename = str(src)
            task.destination_path = destination
            task.replace_existing = True
            task.automated = True
            task.save = False
            ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            if not task.imported_object_paths:
                raise RuntimeError('No import ' + name)
        sound = library.load_asset(path)
        if not isinstance(sound, ue.SoundWave):
            raise RuntimeError('Not a SoundWave ' + name)
        if not verify:
            sound.set_editor_property('looping', key == 'Depth')
            if not library.save_loaded_asset(sound, only_if_is_dirty=False):
                raise RuntimeError('Save failed ' + name)
        if sound.get_editor_property('looping') != (key == 'Depth') or abs(sound.get_editor_property('duration') - duration) > .02:
            raise RuntimeError('Invalid playback ' + name)
    ue.log('PUMP AUDIO READY ' + str(len(KIT)))


if __name__ == '__main__':
    run()
