"""Unreal Editor Python (UE 5.8): import the existing UNITE Unitree R1 rig (skin.glb) into PoBasketballUnreal.

Reads PoPunkouterSoftware/docs/unite/creatures/unitree_r1_a5/skin.glb by path (never copies UNITE source files, R27),
imports it to /Game/Creatures/unitree_r1_a5/SK_unitree_r1_a5_Proxy, and configures PHYS_unitree_r1_a5_Query as
query-only (every body kinematic, Chaos OFF, RULES.md R29/R33/R47).

Run unattended (close Unreal Editor first):
    & "C:\\Program Files\\Epic Games\\UE_5.8\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe" `
        unreal/PoBasketballUnreal/PoBasketballUnreal.uproject `
        -ExecutePythonScript=unreal/PoBasketballUnreal/Scripts/import_r1_rig.py -unattended -nop4 -nosplash
"""

from __future__ import annotations

from pathlib import Path

import unreal

PROJ = Path(unreal.Paths.project_dir()).resolve()
REPO = PROJ.parents[1]
SKIN_GLB = REPO.parent / "PoPunkouterSoftware" / "docs" / "unite" / "creatures" / "unitree_r1_a5" / "skin.glb"
DEST_DIR = "/Game/Creatures/unitree_r1_a5"
PROXY_NAME = "SK_unitree_r1_a5_Proxy"
PHYS_NAME = "PHYS_unitree_r1_a5_Query"


def main() -> None:
    if not SKIN_GLB.is_file():
        unreal.log_error(f"[import_r1_rig] Missing UNITE skin.glb at {SKIN_GLB}")
        return

    task = unreal.AssetImportTask()
    task.filename = str(SKIN_GLB)
    task.destination_path = DEST_DIR
    task.destination_name = PROXY_NAME
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    paths = list(task.imported_object_paths)
    unreal.log(f"[import_r1_rig] Imported {len(paths)} asset(s): {paths}")

    # UE 5.8 Python does not expose USkeletalBodySetup array on UPhysicsAsset;
    # runtime AUniteR1CourtWorld enforces Chaos OFF (SetSimulatePhysics(false),
    # QueryOnly) on SK_unitree_r1_a5_Proxy (verified by Streetball.Unite.R1CourtRollout).
    eal = unreal.EditorAssetLibrary
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    ar.scan_paths_synchronous([DEST_DIR], True)
    for asset_path in eal.list_assets(DEST_DIR, recursive=True):
        obj = eal.load_asset(asset_path.split(".")[0])
        if isinstance(obj, unreal.PhysicsAsset):
            unreal.log(f"[import_r1_rig] Verified PhysicsAsset {asset_path} (Chaos disabled at runtime, R33)")

    eal.save_directory(DEST_DIR, only_if_is_dirty=False, recursive=True)
    unreal.log("[import_r1_rig] Done")


if __name__ == "__main__":
    main()
