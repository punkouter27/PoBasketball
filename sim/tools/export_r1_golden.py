"""Export PoPunkouterSoftware/docs/unite/creatures/unitree_r1_a5/golden_role_obs.npz to JSON for UE5 C++ tests.

Writes unreal/PoBasketballUnreal/Saved/UniteR1/golden_unitree_r1_a5.json (git-ignored derived test artifact).
"""

from __future__ import annotations

import json
import pathlib

import numpy as np

REPO = pathlib.Path(__file__).resolve().parents[2]
UNITE_R1 = REPO.parent / "PoPunkouterSoftware" / "docs" / "unite" / "creatures" / "unitree_r1_a5"
OUT = REPO / "unreal" / "PoBasketballUnreal" / "Saved" / "UniteR1" / "golden_unitree_r1_a5.json"


def main() -> int:
    contract = json.loads((UNITE_R1 / "contract.json").read_text(encoding="utf-8"))
    z = np.load(UNITE_R1 / "golden_role_obs.npz")
    roles = list(contract["roles"]["canonical_order"])
    jnt_by_role = {j["role"]: j["name"] for j in contract["morphology"]["joints"] if j.get("role")}

    cases = []
    for i in range(z["obs"].shape[0]):
        jp = json.loads(str(z["joint_pos_json"][i]))
        jv = json.loads(str(z["joint_vel_json"][i]))
        role_pos = [float(jp.get(jnt_by_role[r], 0.0)) if r in jnt_by_role else 0.0 for r in roles]
        role_vel = [float(jv.get(jnt_by_role[r], 0.0)) if r in jnt_by_role else 0.0 for r in roles]
        cases.append(
            {
                "role_pos": role_pos,
                "role_vel": role_vel,
                "prev_action": [float(x) for x in z["prev_action"][i]],
                "pelvis_quat": [float(x) for x in z["pelvis_quat"][i]],
                "pelvis_angvel": [float(x) for x in z["pelvis_angvel"][i]],
                "command": [float(x) for x in z["command"][i]],
                "gait_phase": float(z["gait_phase"][i]),
                "obs": [float(x) for x in z["obs"][i]],
            }
        )

    payload = {
        "creature": contract["creature"],
        "contract_version": int(contract["contract_version"]),
        "interface_sha256_16": contract["hashes"]["interface_sha256_16"],
        "cases": cases,
    }
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(payload), encoding="utf-8")
    print(f"wrote {len(cases)} golden cases -> {OUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
