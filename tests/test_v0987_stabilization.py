"""v0.9.87 reproducible generation, physical reachability and regression tests."""
from pathlib import Path
import hashlib
import sys
import time
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'generator'))
from generate import generate, collision_safe_route


def test_large_maps_have_radius_safe_exits_and_stable_seeds():
    for size in (25, 39, 55, 75):
        for seed in (1, 17, 2026, 9942):
            level, exit_pos, distance = generate(seed, size)
            assert level == generate(seed, size)[0]
            assert collision_safe_route(level.splitlines(), (1, 1), exit_pos, .20)
            assert distance > 0
            assert all(len(row) == size for row in level.splitlines())
            assert all(c == '#' for c in level.splitlines()[0])


def test_distinct_seeds_produce_distinct_architecture():
    for size in (25, 39, 55):
        fingerprints = {hashlib.sha256(generate(seed, size)[0].encode()).hexdigest()
                        for seed in range(8)}
        assert len(fingerprints) == 8


def test_windows_and_elevation_preserved_in_generated_maps():
    for seed in range(30):
        rows = generate(seed, 39)[0].splitlines()
        for y in range(1, 38):
            for x in range(1, 38):
                if rows[y][x] == 'W':
                    assert ((rows[y][x-1] not in '#W' and rows[y][x+1] not in '#W')
                            or (rows[y-1][x] not in '#W' and rows[y+1][x] not in '#W'))


def test_large_map_generation_bounded():
    # Generous guard catches the former component x connected quadratic bridge
    # without treating incidental CI machine load as a tight benchmark.
    start = time.monotonic()
    generate(2026, 75)
    assert time.monotonic() - start < 20.0
