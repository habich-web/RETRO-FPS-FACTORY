from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class TestWindowsSpacePath(unittest.TestCase):
 def test_launcher_maps_and_unmaps(self):
  s=(ROOT/'build_windows.bat').read_text()
  self.assertIn('subst %%D:',s)
  self.assertIn('subst %RFF_DRIVE% /d',s)
  self.assertIn('build_log.txt',s)
  self.assertIn('pause',s)
 def test_cmake_cache_preserved(self):
  s=(ROOT/'tools/build_windows_core.bat').read_text()
  self.assertNotIn('rmdir /s /q "build"',s)
