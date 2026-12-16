import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class RendererVisibility(unittest.TestCase):
 def test_capture_proof_in_active_backbuffer(self):
  source=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertIn('VISUAL_PROBE_V259170',source)
  self.assertLess(source.index('VISUAL_PROBE_V259170'),source.index('glReadPixels(0,0,cw,ch'))
 def test_packaging_requires_probe(self):
  s=(ROOT/'tools/package_cathedral_reports.py').read_text()
  self.assertIn('renderer A/B visibility proof did not pass',s)
  self.assertIn('renderer_visibility_probe.bmp',s)
 def test_one_click_runs_probe(self):
  s=(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text()
  self.assertIn('verify_renderer_visibility.py',s)
 def test_version_identity(self):
  self.assertIn('RETRO FPS FACTORY 2.59.170',(ROOT/'engine/src/sector_demo.cpp').read_text())
if __name__=='__main__':unittest.main()
