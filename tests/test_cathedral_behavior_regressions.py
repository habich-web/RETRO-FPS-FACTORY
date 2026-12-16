"""Negative controls: genuine geometry regressions must fail the FAST_DEV probes."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import cathedral_behavior as behavior


class CathedralNegativeControls(unittest.TestCase):
    def test_geometry_mutations_are_detected(self):
        mutations = [
            ('engine/src/sector_demo.cpp', 'art.basalt); // v2.70: use cathedral masonry',
             'art.ceiling); // v2.70: use cathedral masonry', 'mesh'),
            ('engine/src/cathedral_geometry.hpp', 'spring+rise*pointed*endCap',
             'spring+rise*endCap', 'profile'),
            ('engine/src/renderer.cpp', 'trimY0=north?y+.055:double(y)',
             'trimY0=double(y)', 'molding'),
            ('engine/src/sector_demo.cpp', 'wall.neighbor>=0 || isDoorWall(index,wi,doors)',
             'wall.neighbor>=0', 'ownership'),
            ('engine/src/cathedral_geometry.hpp', 'bearingInset=.10',
             'bearingInset=.18', 'supports'),
        ]
        for filename, old, new, case in mutations:
            with self.subTest(case=case), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                for relative in ('engine/src/sector_demo.cpp', 'engine/src/renderer.cpp',
                                 'engine/src/cathedral_geometry.hpp', 'engine/include/sector_world.hpp',
                                 'tests/cathedral_fast_dev_probe.cpp', 'engine/include/architectural_visibility.hpp'):
                    target = root/relative
                    target.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(behavior.ROOT/relative, target)
                target = root/filename
                text = target.read_text()
                self.assertIn(old, text, 'negative control must actually modify production code')
                target.write_text(text.replace(old, new))
                with patch.object(behavior, 'ROOT', root):
                    with self.assertRaises(subprocess.CalledProcessError) as failure:
                        behavior.run(case)
                    self.assertEqual(failure.exception.returncode, 1,
                                     'must fail a behavior assertion, not compilation')
                    self.assertIn('FAIL:', failure.exception.stderr,
                                  'toolchain failures must never satisfy a negative control')
                    self.assertEqual(Path(failure.exception.cmd[0]).stem, 'probe',
                                     'only the compiled probe may reject a mutation')


if __name__ == '__main__':
    unittest.main()
