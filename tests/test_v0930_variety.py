import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate
from build_game import build

class Variety930(unittest.TestCase):
    def test_levels_are_repeatable_and_bounded(self):
        for size in (9,25,39,99):
            for seed in (0,1,2,17,123456):
                a=generate(seed,size)
                self.assertEqual(a,generate(seed,size))
                rows=a[0].splitlines()
                self.assertEqual(len(rows),size)
                self.assertTrue(all(len(row)==size for row in rows))
                self.assertTrue(all(c=='#' for c in rows[0]+rows[-1]))
                self.assertEqual(sum(row.count('E') for row in rows),1)
    def test_profile_has_new_roster_and_mission_fields(self):
        with tempfile.TemporaryDirectory() as d:
            manifest=build(Path(d),4321)
            cfg=(Path(d)/'games/default/profile.cfg').read_text()
            self.assertIn('enemy_roster=',cfg)
            self.assertIn('mission_modifier=',cfg)
            self.assertEqual(manifest['enemy_roster'],dict(line.split('=',1) for line in cfg.splitlines())['enemy_roster'])
    def test_runtime_consumes_roster(self):
        root=Path(__file__).resolve().parents[1]
        self.assertIn('profile.enemyRoster', (root/'engine/src/combat.cpp').read_text())
        self.assertIn('enemy_roster', (root/'engine/src/game_profile.cpp').read_text())
if __name__=='__main__': unittest.main()
