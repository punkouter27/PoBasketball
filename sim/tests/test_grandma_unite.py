"""The UNITE grandma source (sim/assets/grandma_unite.xml) must stay standable and match its generator.

sim/tools/build_grandma_unite.py derives it from PoRaceUnreal's grandma; the UNITE registry builds the `grandma`
creature from it. These checks hold the three fixes in place: level soles, the CoM over the mid-foot at the home
pose, and ankle authority well above the static need (unitree_r1_a5, which learns to stand, has 3.2x).
"""

import importlib.util
import pathlib

import pytest

ROOT = pathlib.Path(__file__).resolve().parents[2]
ASSET = ROOT / "sim" / "assets" / "grandma_unite.xml"
TOOL = ROOT / "sim" / "tools" / "build_grandma_unite.py"


def _tool():
    spec = importlib.util.spec_from_file_location("build_grandma_unite", TOOL)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


@pytest.fixture(scope="module")
def report():
    return _tool().balance_report(ASSET.read_text(encoding="utf-8"))


def test_soles_are_level_on_the_floor(report):
    assert all(0.0 <= z <= 0.2 for z in report["soles_cm"].values()), report["soles_cm"]


def test_centre_of_mass_is_over_the_mid_foot(report):
    assert 2.0 <= report["com_ahead_of_ankles_cm"] <= 8.0, report


def test_ankle_authority_beats_the_static_need(report):
    assert report["authority"] >= 3.0, report


def test_committed_file_matches_its_generator():
    tool = _tool()
    if not tool.SRC.is_file():
        pytest.skip("PoRaceUnreal is not checked out beside this repo; the committed file is self-contained")
    assert ASSET.read_text(encoding="utf-8") == tool.derive(tool.SRC.read_text(encoding="utf-8"))
