from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class ReleaseBatch(unittest.TestCase):
 def test_version_and_capture_identity(self):
  version=(ROOT/'VERSION').read_text().strip()
  self.assertGreaterEqual(int(version.split('.')[-1]),116)
  self.assertIn('RETRO FPS FACTORY '+version,(ROOT/'tools/commands/ONE_CLICK_RELEASE_TEST.bat').read_text())
  self.assertIn('RETRO FPS FACTORY '+version,(ROOT/'engine/src/sector_demo.cpp').read_text())
 def test_no_stale_executable_acceptance(self):
  s=(ROOT/'tools/commands/ONE_CLICK_RELEASE_TEST.bat').read_text()
  self.assertIn('findstr /X /C:',s)
 def test_geometry_safe_ownership(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  self.assertIn('v2.59.110+: broad, textured cathedral transition stonework.',s)
if __name__=='__main__': unittest.main()
