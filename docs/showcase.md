# Diagnostics overlay, idle demo mode and editor-exposed reward config

Po Game Standard C9 / C10 / C12 / C13. Code: `unreal/PoBasketballUnreal/Source/PoBasketballUnreal/StreetballShowcase.*` and `StreetballRewardConfig.*` (this repo's own copy).

## Diagnostics overlay (Tab)
`Tab` (or the 44 px "i" button top-right on touch devices; `-ShowcaseTouch` shows it on desktop) toggles an opaque
panel (#121826, text #e6e9f2, ~14:1) with FPS, the current episode reward, inference latency (rolling mean of the last
60 policy steps, ms) and the curriculum stage. `-DiagOverlay` starts with it open.

**Benchmark sim speed** (button in the panel, or `B` while it is open): loads `scene.xml` into a second MuJoCo instance
and steps it on a worker thread for `BenchmarkSeconds` (1.5 s), resetting to the `stand` keyframe every 5 simulated
seconds like a training episode, then shows physics steps/s and the real-time factor (about 13-19 k steps/s, 26-38x real
time on the dev PC). It is labelled as a CPU, single-environment proxy: the trainer runs MuJoCo Warp on the GPU in
`sim/` (thousands of worlds), whose throughput this does not measure. Buttons are white on #4f46e5 (~6.3:1).

Game hook: AStreetballWorld: its episode reward, `UPolicyRunner::LastInferenceMs` per control step, the active policy's training level (from the policy's .json sidecar). Demo mode switches to Watch and hides the HUD widget.

## Idle demo mode
After `IdleSeconds` (30 s) without keyboard, mouse, touch or gamepad input (frames longer than `MaxIdleFrameSeconds`,
0.25 s, such as shader warm-up or a level load, do not count as idle time): the HUD hides, every agent runs on its
trained policy (inference only) and the showcase cameras cycle every `CameraDwellSeconds` (7 s): Broadcast, Follow, Orbit (ABroadcastCamera modes). Any input
returns control and restores the HUD, mode and camera. A small "Demo - press any key" hint stays at the bottom.

## Editor-first config
- `UStreetballShowcaseConfig` (DataAsset): idle threshold, camera list, dwell time, overlay key, latency window, touch button.
- `UStreetballRewardConfig` (DataAsset): penalty weights `TorqueSqWeight`, `JointAngVelSqWeight`, `ActionRateSqWeight`,
  `FootSlipWeight` and the curriculum stages (name, threshold, metric).
- The assets in use are `/Game/Project/DataAssets/DA_ShowcaseConfig` and `DA_RewardConfig` (Project Settings > Game >
  Streetball Showcase, saved in `Config/DefaultGame.ini`); empty = the C++ defaults.
- The defaults mirror `shared/reward_config.json`, which the Python trainer reads; a pytest (`test_unreal_reward_mirror.py`) fails when the
  two differ. Change both together.

foot_slip was added on 2026-11-20; the shipped policies in shared/policies predate it and were NOT retrained (reward_penalties.md). Changing a weight only affects future training runs.

## Unattended check
`UnrealEditor.exe <uproject> -game -windowed -ResX=1600 -ResY=900 -ShowcaseCapture=<dir> -ShowcaseTouch` writes
`overlay_on.png`, `overlay_off.png`, `demo_a.png`, `demo_b.png` into `<dir>` (demo shots after 35 s and one dwell later),
then quits. `-ShowcaseIdle=<s>` overrides the idle threshold; `-ShowcaseBenchmark` runs the sim benchmark first so
`overlay_on.png` shows its result. Run it at `-ResX=1600 -ResY=900` and `-ResX=450 -ResY=800`: below 900 px wide (or
portrait) the HUD stacks its banner, policy badge, telemetry and key hints bottom-left above the version stamp.

Automation tests: `Streetball.Showcase.IdleDemoIgnoresLongFrames`, `.OverlayAndSimBenchmark`, `.TimeOfDayModel`,
`.HUDLayoutLandscapeAndPortrait`, `.ConfigDataAssets` (the reward DataAsset equals `shared/reward_config.json`).

## Time of day (2026-11-24)
`UCourtTimeOfDaySubsystem` (`CourtTimeOfDay.h/.cpp`) moves the level's movable directional light through a 24 h day, turns
it into a dim blue moon below −3° sun elevation, scales the sky light, and from `LampsOnHour` to `LampsOffHour` lights one
spot light per `SM_StreetLight` PCG instance (created once, after the PCG output has stopped growing). An unbound
post-process volume holds exposure at `NightExposureEV100` at night (blended by sun angle). Settings: `DA_ShowcaseConfig`
› TimeOfDay. `StartHour = -1` starts at the hour matching the level's saved sun, so the first frame matches the old look.
Command line: `-TimeOfDay=<hour>`, `-TimeOfDayFreeze`. Captures: `Scripts/capture_time_of_day.ps1`; report:
`SCREENSHOTS/20261124_time_of_day/index.html`. MegaLights is not enabled (needs hardware ray tracing; see DefaultEngine.ini).
Test: `Streetball.Showcase.TimeOfDayModel`.

## Broadcast replays (Movie Render Queue, 2026-11-24)
`Scripts/make_broadcast_render.py` (run once through `run_headless.ps1 -ExecutePythonScript=...`) builds
`/Game/Project/Core/Cinematics/LS_Broadcast` (empty 12 s sequence: with no camera cut MRQ renders through the player's
camera, the live broadcast camera) and `MRQ_Broadcast` (1920x1080 PNG, 30 fps, 8 temporal samples, 60 warm-up frames,
game mode kept as `StreetballGameMode`). `Scripts/render_broadcast.ps1 [game args]` renders the live game into
`Saved/MovieRenders/<date>_<time>/`. The sim steps on MRQ's fixed frame time (USimClock accumulator), so a render is
reproducible from its arguments. No HUD in the frames.

## Local Megascans (2026-11-24)
Fab Megascans (Standard License) are used **locally only**: this repo is public and the licence does not allow
redistributing the files, so `Content/Art/Raw/Megascans/` and `/Game/Project/Environments/Megascans/` are git-ignored.
`Content/Art/megascans.json` lists the Fab listings, their 2K zips and the material parameters they fill;
`Scripts/import_megascans.py` imports whatever zips are in `~/Downloads` (or `STREETBALL_DOWNLOADS`), and
`AStreetballWorld::ApplyLocalScans` applies a target only when all its textures load. Without them (fresh clone) the
procedural materials render as before. In use: the asphalt scan under `M_CourtAsphalt` (`ScanAmount` etc.). Report:
`SCREENSHOTS/20261124_megascans/index.html`.
