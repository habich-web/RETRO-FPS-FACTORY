import json
import tempfile
import unittest
from pathlib import Path
from generator.build_game import build

class GameProfileTests(unittest.TestCase):
    def test_reproducible_profile(self):
        with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
            x=build(Path(a), 12123)
            y=build(Path(b), 12123)
            self.assertEqual(x,y)
            self.assertEqual((Path(a)/'games/default/profile.cfg').read_bytes(),(Path(b)/'games/default/profile.cfg').read_bytes())
    def test_different_seeds_change_profile(self):
        with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
            x=build(Path(a), 12123)
            y=build(Path(b), 12124)
            self.assertNotEqual(x['game_id'],y['game_id'])
            self.assertTrue(any(x[k]!=y[k] for k in ('enemy_hp','enemy_speed','enemy_density','palette','faction')))
    def test_profile_fields_written(self):
        with tempfile.TemporaryDirectory() as a:
            m=build(Path(a), 42)
            profile=(Path(a)/'games/default/profile.cfg').read_text()
            for key in ('enemy_hp','enemy_speed','enemy_density','enemy_damage','enemy_ranged_damage','palette','lighting','pickups'):
                self.assertIn(key+'=',profile)
                self.assertIn(key,m)
if __name__=='__main__': unittest.main()
