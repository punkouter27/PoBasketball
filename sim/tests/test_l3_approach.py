import pytest

torch = pytest.importorskip("torch", reason="PyTorch not installed (run in sim/.venv)")

from streetball import obs as obs_spec  # noqa: E402 (after importorskip)
from streetball.levels import make  # noqa: E402


class ApproachEnv:
    N = 2
    N_ACT = obs_spec.N_JOINTS
    device = torch.device("cpu")
    control_dt = 0.25

    def __init__(self):
        self.H = torch.eye(3).repeat(self.N, 1, 1)
        self.p_pelvis = torch.tensor([[0.0, 0.0, 1.0], [0.0, 0.0, 1.0]])
        self.p_ball = torch.tensor([[2.0, 0.0, 0.1205], [0.4, 0.0, 0.1205]])
        self.v_pelvis = torch.zeros(self.N, 3)
        self.prev_action = torch.zeros(self.N, self.N_ACT)


def test_approach_level_targets_ball_and_stops_without_pickup_objective():
    level = make("l3_approach")
    env = ApproachEnv()
    env.v_pelvis[1, 0] = 0.5
    level.attach(env)
    level.prev_dist[:] = torch.tensor([2.0, 0.4])
    level.r_torso_upright = lambda: torch.ones(env.N)
    level.r_height = lambda **kwargs: torch.ones(env.N)
    level.r_heel_toe_stride = lambda: torch.ones(env.N)
    level.penalties = lambda: torch.zeros(env.N)
    level.p_action_jerk = lambda: torch.zeros(env.N)

    task = level.task_block(None)
    assert torch.allclose(task[:, 0], torch.ones(env.N))
    assert torch.equal(task[:, 1], torch.zeros(env.N))
    assert task[0, 2].item() == 2.0
    assert task[0, 3] > task[1, 3]
    assert level.task_mirror()[1][1] == -1.0

    level.reward()
    assert level.episode_success().tolist() == [False, False]
    assert level.terminated().tolist() == [False, False]
    level.reward()
    assert level.episode_success().tolist() == [False, False]
    env.v_pelvis[1, 0] = 0.0
    level.reward()
    assert level.episode_success().tolist() == [False, False]
    level.reward()
    assert level.episode_success().tolist() == [False, True]
    assert level.terminated().tolist() == [False, True]
    assert level.pass_fraction == 0.8


def test_approach_curriculum_widens_with_success_and_uses_full_range_in_eval():
    level = make("l3_approach")
    level.attach(ApproachEnv())
    level.train_steps = 0.0

    assert torch.isclose(level._max_spawn_distance(), torch.tensor(1.2))
    level.success_ema.fill_(0.35)
    assert torch.isclose(level._max_spawn_distance(), torch.tensor(3.1))
    level.success_ema.fill_(0.6)
    assert level._max_spawn_distance().item() == 5.0

    level.success_ema.zero_()
    level.train_steps = float("inf")
    assert level._max_spawn_distance().item() == 5.0

    level.train_steps = 0.0
    level.success_ema.fill_(0.165)
    assert torch.isclose(level._max_spawn_distance(), torch.tensor(1.694))


def test_approach_curriculum_ema_tracks_completed_episodes():
    level = make("l3_approach")
    level.attach(ApproachEnv())
    level._has_episode[:] = True
    level.done_ok[:] = torch.tensor([True, False])

    level._update_success_ema(torch.arange(2))

    assert torch.isclose(level.success_ema, torch.tensor(0.025))
