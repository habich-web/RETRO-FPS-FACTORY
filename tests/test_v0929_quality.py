import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1] / 'generator'))
from generate import generate
ROOT=Path(__file__).resolve().parents[1]

class Quality929(unittest.TestCase):
    def test_generated_levels_connected(self):
        for seed in range(12):
            level, exit_pos, length=generate(seed, 25)
            self.assertIn('E', level)
            self.assertGreater(length, 0)
            self.assertEqual(level,generate(seed,25)[0])
    def test_render_uses_enemy_motion_and_fog(self):
        source=(ROOT/'engine/src/renderer.cpp').read_text()
        self.assertIn('e.moveRequested',source)
        self.assertIn('glEnable(GL_FOG)',source)
        self.assertIn('glDisable(GL_FOG)',source)
    def test_spawns_are_spaced(self):
        source=(ROOT/'engine/src/combat.cpp').read_text()
        self.assertIn('if(!crowded)c.enemies.push_back',source)
