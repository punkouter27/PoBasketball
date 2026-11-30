# l3_approach_unite_reset_30m: l3_approach -> gate l3_approach

Train 30.0 min, extra `--init runs/l3_approach_curric_30m/best.pt --init-actor-only --freeze-norm --anchor-coef 0.05 --init-std 0.08 --kl-target 0.02 --epochs 3 --lr-max 5e-5 --lr-min 1e-6 --push-max 0`. Every checkpoint evaluated on `l3_approach` (200 episodes).

| Checkpoint | Success | Holds 100 | Falls | Episode s | approach_distance | curriculum_max_distance | curriculum_success_ema | pen_action_rate_sq | pen_ang_vel_xy_sq | pen_com_offset | pen_com_vel_z_sq | pen_foot_slip | pen_joint_ang_vel_sq | pen_power_abs | pen_short_swing | pen_torque_sq | settle_time | speed_target | speed_toward | success |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ckpt_25M.pt | 12.5% | no | 4.5% | 11.4 | 1.216 | 5.000 | 0.257 | -0.001 | -0.006 | -0.019 | 0.000 | -0.023 | -0.004 | 0.000 | 0.000 | -0.019 | 0.020 | 0.456 | 0.216 | 0.000 |
| best.pt | 24.0% | no | 8.5% | 11.2 | 1.116 | 5.000 | 0.195 | -0.001 | -0.006 | -0.021 | 0.000 | -0.026 | -0.005 | 0.000 | 0.000 | -0.018 | 0.027 | 0.436 | 0.279 | 0.001 |
| model.pt | 19.5% | no | 19.5% | 10.3 | 1.371 | 5.000 | 0.246 | -0.001 | -0.005 | -0.021 | 0.000 | -0.016 | -0.003 | 0.000 | 0.000 | -0.015 | 0.019 | 0.511 | 0.279 | 0.001 |

Failure reasons (share of all episodes, not exclusive):

| Checkpoint | ball_lost | failed_without_falling | not_reached |
|---|---|---|---|
| ckpt_25M.pt | 0.0% | 83.0% | 87.5% |
| best.pt | 0.0% | 67.5% | 76.0% |
| model.pt | 0.0% | 61.0% | 80.5% |

**Passed the gate:** none.
