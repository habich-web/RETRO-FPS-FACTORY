from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate
from multifloor import make_upper, upper_connected

def test_reproducible_stacked_occupancy():
    for seed in range(25):
        level,*_=generate(seed,39)
        upper=make_upper(level,seed)
        assert upper==make_upper(level,seed)
        assert upper_connected(upper)
        assert len(upper.splitlines())==39
        assert all(len(row)==39 for row in upper.splitlines())
        assert set(''.join(upper.splitlines()))<=set('#.ATB')

def test_ground_level_unchanged():
    for seed in (1,17,2026):
        ground,*_=generate(seed,39)
        make_upper(ground,seed)
        assert ground==generate(seed,39)[0]
