# grandma on UNITE: why she could not stand, the body fix, and the v3 brain (2026-11-30)

## Result

| Brain (UNITE store) | Body | Steps | Eval corners passed | Fails |
|---|---|---|---|---|
| `grandma_stand_v1_dev` (now `legacy`) | PoRaceUnreal export | 10.4M | 0 / 10 | all, ~48 falls/min |
| v2 (stopped at 3.1M, not published) | PoRaceUnreal export, fixed PPO trainer | 3.1M | — | episodes stuck at 1.3 s |
| **`grandma_stand_v3_dev`** | **`sim/assets/grandma_unite.xml`** | 10.5M | **8 / 10** | push (6 falls/min, torque at 100 %), slope (42 falls/min) |

v3 is published at release tier but is not portable: R41 needs all 10. It fails the same two corners as the R1 run
the fixed trainer was tuned on. Run reports: `/global/reports` (pobasketball-grandma-stand-v1 / -v3).
Browser parity on the new body: worst joint gap 3.0e-5 degrees over 6 s (`scripts/unite-live/parity.mjs`).

![grandma v3 training](grandma_stand_v3_training.png)

## Why v1 and v2 could not learn

Measured on the contract's default pose (scripts in the session, numbers reproduced by
`sim/tools/build_grandma_unite.py --report`):

- Her centre of mass sat **13.5 cm ahead of her ankles** (shins slant back at the "zero" pose; a person is ~3-5 cm).
- Holding that lean takes **48.6 Nm per ankle**. The most the brain can command through the UNITE action map is
  kp 50 x 0.73 rad reachable = **36.5 Nm: 0.8x** of the need. Every humanoid that learns to stand has more:
  unitree_r1_a5 3.2x, g1 2.4x. No controller can hold a lean its actuators cannot hold.
- Her right sole floated 2 cm above the floor (asymmetric export).
- Ruled out: actuator damping (`kd: null` is the actuator's D term; every joint has passive damping 2.5-5),
  solver iterations, integrator, torque limits x2, kp x4 (all still fell at ~0.9 s).

## The fix (a UNITE contract change, done the UNITE way)

`sim/tools/build_grandma_unite.py` derives `sim/assets/grandma_unite.xml` from PoRaceUnreal's generated file
(re-runnable, `--check` for drift, guarded by `sim/tests/test_grandma_unite.py`):

1. level soles (right foot box and site as low as the left);
2. balanced `home` keyframe: hips -0.30, knees +0.25, ankles +0.05 (feet flat), CoM 5.3 cm ahead of the ankles;
3. ankle kp 50 -> 100 (pitch and roll), under the unchanged 90 / 30 Nm limits.

Ankle authority 0.8x -> **3.8x**. Then, in PoPunkouterSoftware/docs/unite: the `grandma` registry entry in
`tools/build_creatures.py` points here; `build_creatures.py grandma`, `role_obs.py --golden grandma`,
`check_creatures.py`, `validate.py`, `emit_contract.py --selftest` and `build_creatures.py --check` all pass. The
interface hash is unchanged (`94377eba...`); the morphology and physics hashes changed, so v1 was republished
`--legacy` (`brains.py check` asks for exactly that) and loaders refuse it. PoRaceUnreal's own file and its
grandfathered grandma brains are untouched. No repo's `contracts.lock.json` pinned grandma.

## What the curve says, and next

She learned to stand by ~2M steps (peak 14 s episodes, ~1 fall/min), then lost stability as the curriculum ramped
the randomisation up, and ended at ~2.5-3 s training episodes. Per corner, though, only push and slope fail. Next:

- fine-tune from v3 on the two failing corners (more pushes and slopes, heavier torque-saturation and
  joint-stop penalties), as the R1 `r1_stand_hard` job does;
- keep the best chunk by certified eval instead of the last checkpoint (the peak at ~2.7M was not kept):
  a grandma job in PoPunkouterSoftware's `scripts/global/unite_pipeline.py` needs a small adapter for
  `unite_train.py`'s `--resume-from` style;
- slope is a gravity tilt in `unite_eval.py`; the R1 notes flag it too. Worth a look before over-fitting to it.
