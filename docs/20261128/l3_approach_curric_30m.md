# l3_approach_curric_30m: l3_approach -> gate l3_approach

Train 30.0 min, extra `--init runs/l3_approach_walk_4h/model.pt --init-actor-only --freeze-norm --kl-target 0.02 --epochs 3 --lr-max 1e-4 --lr-min 1e-6 --anchor-coef 0.01 --init-std 0.1 --sym-coef 0.1`. Every checkpoint evaluated on `l3_approach` (200 episodes).

| Checkpoint | Success | Holds 100 | Falls | Episode s | approach_distance | curriculum_max_distance | curriculum_success_ema | pen_action_rate_sq | pen_ang_vel_xy_sq | pen_com_offset | pen_com_vel_z_sq | pen_foot_slip | pen_joint_ang_vel_sq | pen_power_abs | pen_short_swing | pen_torque_sq | settle_time | speed_target | speed_toward | success |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ckpt_25M.pt | 19.0% | no | 54.0% | 7.6 | 1.713 | 5.000 | 0.092 | -0.001 | -0.011 | -0.020 | 0.000 | -0.018 | -0.004 | 0.000 | 0.000 | -0.019 | 0.011 | 0.623 | 0.418 | 0.001 |
| best.pt | 29.0% | no | 8.5% | 10.8 | 1.219 | 5.000 | 0.251 | -0.001 | -0.006 | -0.023 | 0.000 | -0.030 | -0.005 | 0.000 | 0.000 | -0.017 | 0.014 | 0.464 | 0.394 | 0.001 |
| model.pt | 14.0% | no | 10.0% | 11.3 | 1.310 | 5.000 | 0.121 | -0.001 | -0.005 | -0.031 | 0.000 | -0.018 | -0.003 | 0.000 | 0.000 | -0.014 | 0.027 | 0.504 | 0.236 | 0.000 |

Failure reasons (share of all episodes, not exclusive):

| Checkpoint | ball_lost | failed_without_falling | not_reached |
|---|---|---|---|
| ckpt_25M.pt | 0.0% | 27.0% | 81.0% |
| best.pt | 0.0% | 62.5% | 71.0% |
| model.pt | 0.0% | 76.0% | 86.0% |

**Passed the gate:** none.
