"""Static SDL3/OpenGL source contract, NOT a compiled or visual renderer test."""
import re
import unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "engine/src/sector_demo.cpp").read_text(encoding="utf-8")
class RendererContract(unittest.TestCase):
    def test_art_initializer_matches_fields(self):
        fields = re.search(r"struct Art\s*\{(.*?)\};", SOURCE, re.S).group(1)
        names = re.findall(r"\b([a-zA-Z_][a-zA-Z0-9_]*)\s*=\s*0", fields)
        init = re.search(r"Art createArt\(\)\s*\{\s*Art a\{(.*?)\};", SOURCE, re.S).group(1)
        styles = re.findall(r"texture\(\d+\)", init)
        self.assertEqual(len(names), len(styles), (names, styles))
        self.assertEqual(len(set(names)), len(names))
    def test_animated_enemy_textures_exist(self):
        fields = re.search(r"struct Art\s*\{(.*?)\};", SOURCE, re.S).group(1)
        for name in ("enemyWalk", "enemyAttack", "enemyBack", "enemySide"):
            self.assertIn(name + "=0", fields)
    def test_billboard_arguments_and_call_sites(self):
        self.assertRegex(SOURCE, r"void billboard\(sector::V pos,double bottom,double tall,double wide,double yaw,GLuint tex")
        self.assertIn('angle,art.prop)', SOURCE)
        self.assertIn('angle,art.barrel)', SOURCE)
    def test_depth_and_audio(self):
        for token in ("SDL_GL_DEPTH_SIZE,24", "GL_DEPTH_BUFFER_BIT", "glEnable(GL_DEPTH_TEST)", "SDL_INIT_AUDIO", "SDL_OpenAudioDeviceStream"):
            self.assertIn(token, SOURCE)
    def test_no_legacy_initializer_overflow(self):
        self.assertIn('enemyWalk=0,enemyAttack=0', SOURCE)
if __name__ == "__main__": unittest.main()
