"""Exercise the actual mesh builder without requiring an OpenGL context."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

class PortalStoneMeshTests(unittest.TestCase):
    def test_geometry_and_material_coordinates(self):
        from cathedral_behavior import compiler_environment, checked_run
        compiler, environment = compiler_environment()
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / ('portal_stone_mesh_tests.exe' if Path(compiler[0]).stem.lower() == 'cl' else 'portal_stone_mesh_tests')
            source = ROOT / 'tests/portal_stone_mesh_tests.cpp'
            if Path(compiler[0]).stem.lower() == 'cl':
                args = ['/nologo', '/std:c++20', '/EHsc', '/UNDEBUG', '/I' + str(ROOT / 'engine/src'), str(source), '/Fe:' + str(binary)]
            else:
                args = ['-std=c++20', '-UNDEBUG', '-I' + str(ROOT / 'engine/src'), str(source), '-o', str(binary)]
            checked_run(compiler + args, env=environment, timeout=60)
            checked_run([str(binary)], env=environment, timeout=15)

    def test_doorway_stones_share_one_submission(self):
        source = (ROOT / 'engine/src/renderer.cpp').read_text()
        batch = source.split('constexpr int kVoussoirs=12;', 1)[1].split(
            '// Two stepped impost stones', 1)[0]
        self.assertEqual(batch.count('glBegin(GL_QUADS)'), 1)
        self.assertEqual(batch.count('glEnd()'), 1)
        self.assertIn('.020,alongX,true)', batch)
        self.assertNotIn('glBindTexture', batch)
        self.assertNotIn('glDisable', batch)

if __name__ == '__main__':
    unittest.main()
