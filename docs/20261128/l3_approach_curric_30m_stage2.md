# l3_approach_curric_30m_stage2: l3_approach -> gate l3_approach

Train 30.0 min, extra `--init runs/l3_approach_curric_30m/best.pt --init-actor-only --freeze-norm --kl-target 0.02 --epochs 3 --lr-max 1e-4 --lr-min 1e-6 --anchor-coef 0.01 --init-std 0.1 --sym-coef 0.1`. Every checkpoint evaluated on `l3_approach` (200 episodes).

| Checkpoint | Success | Holds 100 | Falls | Episode s | approach_distance | curriculum_max_distance | curriculum_success_ema | pen_action_rate_sq | pen_ang_vel_xy_sq | pen_com_offset | pen_com_vel_z_sq | pen_foot_slip | pen_joint_ang_vel_sq | pen_power_abs | pen_short_swing | pen_torque_sq | settle_time | speed_target | speed_toward | success |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| ckpt_25M.pt | 6.0% | no | 64.5% | 7.8 | 1.766 | 5.000 | 0.027 | -0.001 | -0.008 | -0.021 | 0.000 | -0.029 | -0.003 | 0.000 | 0.000 | -0.016 | 0.002 | 0.633 | 0.304 | 0.000 |
| best.pt | 18.0% | no | 24.0% | 10.1 | 1.345 | 5.000 | 0.154 | -0.001 | -0.006 | -0.022 | 0.000 | -0.033 | -0.005 | 0.000 | 0.000 | -0.015 | 0.006 | 0.494 | 0.319 | 0.001 |
| model.pt | 8.5% | no | 33.5% | 10.8 | 1.385 | 5.000 | 0.077 | -0.001 | -0.009 | -0.034 | 0.000 | -0.034 | -0.004 | 0.000 | 0.000 | -0.016 | 0.011 | 0.525 | 0.233 | 0.000 |

Failure reasons (share of all episodes, not exclusive):

| Checkpoint | ball_lost | failed_without_falling | not_reached |
|---|---|---|---|
| ckpt_25M.pt | 0.0% | 29.5% | 94.0% |
| best.pt | 0.0% | 58.0% | 82.0% |
| model.pt | 0.0% | 58.0% | 91.5% |

**Passed the gate:** none.
