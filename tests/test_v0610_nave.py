import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "generator"))
from generator.generate import generate

def test_nave_footprint():
    for seed in (0, 1, 42, 999):
        result = generate(seed, 25)
        rows = result[0] if isinstance(result, tuple) else result
        if isinstance(rows, str): rows = rows.splitlines()
        assert len(rows) >= 25
        # At least the central core of the nave must be traversable.
        assert all(rows[y][x] != '#' for y in range(10,15) for x in range(10,15))
