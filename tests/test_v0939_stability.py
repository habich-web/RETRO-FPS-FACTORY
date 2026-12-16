"""Deterministic stress and performance contract for v0.9.39."""
import sys
import unittest
from collections import deque
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'generator'))
from generate import generate

class StabilityTests(unittest.TestCase):
    def test_seed_matrix_and_connected_maps(self):
        for size in (9, 15, 25, 41, 65, 99):
            for seed in (0, 1, 2, 17, 42, 1234, 99999, -7):
                level, exit_pos, distance = generate(seed, size)
                rows = level.splitlines()
                self.assertEqual(len(rows), size)
                self.assertTrue(all(len(row) == size for row in rows))
                self.assertTrue(all(c == '#' for c in rows[0] + rows[-1]))
                self.assertTrue(all(row[0] == row[-1] == '#' for row in rows))
                self.assertEqual(sum(row.count('E') for row in rows), 1)
                self.assertEqual(rows[exit_pos[1]][exit_pos[0]], 'E')
                walk = {(x,y) for y,row in enumerate(rows) for x,c in enumerate(row) if c in '.E'}
                seen={(1,1)}; queue=deque(seen)
                while queue:
                    x,y=queue.popleft()
                    for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                        pos=(x+dx,y+dy)
                        if pos in walk and pos not in seen:
                            seen.add(pos);queue.append(pos)
                self.assertEqual(seen, walk, (size,seed))
                self.assertLessEqual(distance, len(walk))
                self.assertEqual(generate(seed,size), (level,exit_pos,distance))

    def test_invalid_sizes(self):
        for size in (-1, 0, 8, 10, 100, 101):
            with self.assertRaises(ValueError):generate(1,size)

if __name__ == '__main__':unittest.main()
