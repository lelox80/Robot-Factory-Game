"""Import optional, private FactoryOpening sounds without loading the map.

Set OPENING_AUDIO_SOURCE to a folder of approved WAVs outside the checkout.
Plain Python checks the sources only. In Unreal, run this script to import,
then use -VerifyOpeningAudio in a fresh commandlet to verify saved SoundWaves.
Use OPENING_AUDIO_SET=highbay with its own source directory to import the optional high bay set.
Keep individual WAVs and SoundWaves out of public source control.
"""

import os
from pathlib import Path
import wave

ROOT = Path(__file__).resolve().parents[1]
SOURCE = Path(os.environ.get("OPENING_AUDIO_SOURCE", ROOT.parent / "work" / "OpeningAudio" / "WAV"))
DEST = "/Game/Kits/OpeningAudio"
# Each key matches the opening's optional kit. Hoist includes the braking tail.
LENGTHS = {
    "Rain": 21.0,
    "Blackout": 1.6,
    "Wake": 1.5,
    "Hoist": 7.2,
    "DispatchAir": 11.0,
    "Search": 1.5,
    "Lock": 0.4,
}
LOOPS = {"DispatchAir", "Rain"}
if os.environ.get("OPENING_AUDIO_SET") == "highbay":
    LENGTHS = {"ServoStep": .32, "StrikeDrive": .40, "CraneBrake": .85, "HighBay": 43.0}
    LOOPS = {"HighBay"}


def verify_sources(folder):
    for key, duration in LENGTHS.items():
        path = folder / f"A_{key}.wav"
        with wave.open(str(path), "rb") as src:
            channels = 2 if key in {"Rain", "HighBay"} else 1
            if (src.getnchannels(), src.getsampwidth(), src.getframerate()) != (channels, 2, 48000):
                raise ValueError(f"{path.name} requires 48 kHz PCM16 with {channels} channel(s)")
            frames = round(duration * 48000)
            samples = src.readframes(frames)
            if src.getnframes() != frames or len(samples) != frames * 2 * channels or not any(samples):
                raise ValueError(f"{path.name} must contain {duration} s of audio")


def import_kit(ue, verify_only=False):
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    if project != ROOT / "ProductionContinues":
        raise RuntimeError("Run this script in the corresponding ProductionContinues project")
    if not verify_only:
        verify_sources(SOURCE)
    library = ue.EditorAssetLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    for key in LENGTHS:
        name = f"A_{key}"
        if not verify_only:
            task = ue.AssetImportTask()
            task.filename = str(SOURCE / (name + ".wav"))
            task.destination_path = DEST
            task.replace_existing = True
            task.automated = True
            task.save = False
            tools.import_asset_tasks([task])
            if not task.imported_object_paths:
                raise RuntimeError(f"No import result for {name}")
        asset = library.load_asset(f"{DEST}/{name}")
        if not isinstance(asset, ue.SoundWave):
            raise RuntimeError(f"SoundWave import failed for {name}")
        if not verify_only:
            asset.set_editor_property("looping", key in LOOPS)
            if not library.save_loaded_asset(asset, only_if_is_dirty=False):
                raise RuntimeError(f"Could not save {name}")
        if asset.get_editor_property("looping") != (key in LOOPS):
            raise RuntimeError(f"Unexpected loop flag for {name}")
        if abs(asset.get_editor_property("duration") - LENGTHS[key]) > 0.02:
            raise RuntimeError(f"Unexpected duration for {name}")
        ue.log(f"Opening audio ready {name}")
    ue.log(f"OPENING AUDIO PASS {len(LENGTHS)} SoundWaves")


if __name__ == "__main__":
    try:
        import unreal
    except ModuleNotFoundError as exc:
        if exc.name != "unreal":
            raise
        verify_sources(SOURCE)
        print(f"OPENING SOURCES PASS {len(LENGTHS)} WAV files (no Unreal import)")
    else:
        import_kit(unreal, "-verifyopeningaudio" in unreal.SystemLibrary.get_command_line().lower())
