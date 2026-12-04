"""UNITE v3.2 contract lock, world envelope, and legacy-policy registry guards (RULES.md R14, R22, R23, R26, R37, R46)."""

from __future__ import annotations

import json
import pathlib
import subprocess
import sys

import pytest

REPO = pathlib.Path(__file__).resolve().parents[2]
UNITE = REPO.parent / "PoPunkouterSoftware" / "docs" / "unite"
LOCK_PATH = REPO / "contracts.lock.json"
WORLD_PATH = REPO / "world.json"
REGISTRY_PATH = REPO / "agents" / "registry.json"


def test_contracts_lock_is_v3_unitree_r1_a5():
    assert LOCK_PATH.is_file(), "contracts.lock.json is missing (RULES.md Part 1)"
    lock = json.loads(LOCK_PATH.read_text(encoding="utf-8"))
    assert lock["lock_version"] == 2
    by_id = {c["id"]: c for c in lock["creatures"]}
    assert "unitree_r1_a5" in by_id
    r1 = by_id["unitree_r1_a5"]
    assert r1["contract_version"] == 3
    assert r1["n_obs"] == 131 and r1["n_action"] == 28
    assert r1["mujoco"] == "4.1.0"
    assert r1["hashes"]["interface_sha256_16"] == "baa53c0e2ab34bc8"


@pytest.mark.skipif(not UNITE.is_dir(), reason="PoPunkouterSoftware/docs/unite is not present in this checkout")
def test_adopt_creature_drift_check():
    adopt = UNITE / "tools" / "adopt_creature.py"
    for out_dir in ("unreal/PoBasketballUnreal/Source/PoBasketballUnreal/Unite", "sim/streetball/unite"):
        proc = subprocess.run(
            [sys.executable, str(adopt), "--check", "--repo", str(REPO), "--out-dir", out_dir],
            capture_output=True,
            text=True,
            check=False,
        )
        assert proc.returncode == 0, f"adopt_creature --check failed for {out_dir}:\n{proc.stdout}\n{proc.stderr}"


@pytest.mark.skipif(not UNITE.is_dir(), reason="PoPunkouterSoftware/docs/unite is not present in this checkout")
def test_world_json_inside_real_earth_envelope():
    assert WORLD_PATH.is_file(), "world.json is missing (RULES.md R37)"
    checker = UNITE / "tools" / "check_training.py"
    proc = subprocess.run(
        [sys.executable, str(checker), "world", str(WORLD_PATH)],
        capture_output=True,
        text=True,
        check=False,
    )
    assert proc.returncode == 0, f"check_training.py world failed:\n{proc.stdout}\n{proc.stderr}"
    assert "WORLD INSIDE ENVELOPE" in proc.stdout


def test_no_unregistered_bare_onnx_r23():
    """R22/R23: every tracked .onnx is either grandfathered in agents/registry.json or carries a valid UNITE v3 sidecar."""
    assert REGISTRY_PATH.is_file(), "agents/registry.json is missing (RULES.md Part 5)"
    reg = json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
    legacy_paths = {p["path"].replace("\\", "/") for p in reg.get("policies", []) if p.get("status") == "legacy"}
    lock = json.loads(LOCK_PATH.read_text(encoding="utf-8"))
    locked_ifaces = {c["hashes"]["interface_sha256"] for c in lock["creatures"]}

    ignored_roots = {
        "sim/runs",
        "sim/.venv",
        "web/dist",
        "unreal/PoBasketballUnreal/Content/Project/RL_Policies/policies",
        "unreal/PoBasketballUnreal/Saved",
        "unreal/StreetballGym",
        ".venv",
    }
    bad: list[str] = []
    for onnx in sorted(REPO.rglob("*.onnx")):
        rel = onnx.relative_to(REPO).as_posix()
        if any(rel.startswith(p + "/") or rel == p for p in ignored_roots):
            continue
        if rel in legacy_paths:
            continue
        sc_path = onnx.with_suffix(".json")
        if not sc_path.is_file():
            bad.append(f"{rel}: missing sidecar (not registered as legacy)")
            continue
        sc = json.loads(sc_path.read_text(encoding="utf-8"))
        if int(sc.get("contract_version") or 1) != 3:
            bad.append(f"{rel}: contract_version={sc.get('contract_version')} != 3")
        if sc.get("interface_sha256") not in locked_ifaces:
            bad.append(f"{rel}: interface_sha256 matches no locked creature")
    assert not bad, "R23 violations:\n" + "\n".join(bad)
