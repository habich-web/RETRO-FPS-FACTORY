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
 def test_manual_gameplay_benchmark_clears_inherited_diagnostics(self):
  launcher=(ROOT/'tools/commands/BENCHMARK_FPS.bat').read_text()
  for name in ('RETRO_FPS_PORTAL_AUDIT','RETRO_FPS_PORTAL_STEP_AUDIT',
               'RETRO_FPS_GEOMETRY_PROBE','RETRO_FPS_SURFACE_OWNER_PROBE',
               'RETRO_FPS_WALL_AUDIT','RETRO_FPS_ROOF_RAY_PROBE'):
   self.assertIn('set "'+name+'="',launcher)
  self.assertLess(launcher.index('set "RETRO_FPS_PORTAL_AUDIT="'),
                  launcher.index('"%EXE%"\\n'))
 def test_per_frame_portal_envelope_logs_are_opt_in(self):
  source=(ROOT/'engine/src/sector_demo.cpp').read_text()
  start=source.index('if(verbosePortalAudit() && hasValidPortalNeighbor && int(i)<resolvedWallNeighbor){')
  end=source.index('// v2.355:',start)
  audit=source[start:end]
  self.assertIn('PORTAL_VISIBLE_ENVELOPE:',audit)
  self.assertIn('PORTAL_ENVELOPE_ASYMMETRY:',audit)
  self.assertIn('verbosePortalAudit()',source[start-120:start+40])
if __name__=='__main__':unittest.main()
