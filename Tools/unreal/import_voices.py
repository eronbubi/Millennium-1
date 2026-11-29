"""Imports the voice recordings from Art/Audio/VO into the Unreal project.

Every WAV becomes a sound asset with the same name in /Game/Millennium/Audio/VO.
The dialogue player finds the recording of a line by that name, e.g.
r1_awakening_03 for line 3 of the dialogue "r1_awakening".

Run with:  Tools\\RunUnrealPython.ps1 Tools\\unreal\\import_voices.py
"""

import json
import os

import unreal

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCE_DIR = os.path.join(PROJECT_DIR, "Art", "Audio", "VO")
DESTINATION = "/Game/Millennium/Audio/VO"
REPORT = os.path.join(PROJECT_DIR, "Tools", "_out", "voice_import.json")


def main():
    files = sorted(name for name in os.listdir(SOURCE_DIR) if name.lower().endswith(".wav"))
    if not files:
        unreal.log_warning("MIL_VOICE no WAV files in " + SOURCE_DIR)
        return

    tasks = []
    for name in files:
        task = unreal.AssetImportTask()
        task.filename = os.path.join(SOURCE_DIR, name)
        task.destination_path = DESTINATION
        task.destination_name = os.path.splitext(name)[0]
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    report = []
    for name in files:
        asset_name = os.path.splitext(name)[0]
        sound = unreal.EditorAssetLibrary.load_asset(f"{DESTINATION}/{asset_name}")
        report.append(
            {
                "name": asset_name,
                "imported": bool(sound),
                "duration": round(sound.get_editor_property("duration"), 3) if sound else 0.0,
            }
        )

    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    with open(REPORT, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)

    imported = sum(1 for entry in report if entry["imported"])
    unreal.log(f"MIL_VOICE imported {imported} of {len(files)} recordings")


main()
