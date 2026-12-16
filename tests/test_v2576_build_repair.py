import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[1]
class BuildRepair(unittest.TestCase):
 def test_installer_builds_both_required_targets(self):
  s=(R/'tools/shared_sdl3.py').read_text()
  self.assertIn("'SDL3-shared','SDL3_test'",s)
  self.assertIn("'-DSDL_TESTS=OFF'",s)
 def test_timing_runs_on_failure_too(self):
  for n in ('BUILD_AND_LAUNCH.bat','BUILD_ONLY.bat'):
   s=(R/'tools/commands'/n).read_text()
   self.assertIn('start build',s);self.assertIn('stop build --exit-code',s)
   self.assertIn('start quality_gate',s);self.assertIn('stop quality_gate --exit-code',s)
 def test_report_is_persistent(self):
  s=(R/'tools/build_timing.py').read_text()
  self.assertIn('build_timing_history.jsonl',s)
  self.assertIn('build_timing_latest.json',s)
if __name__=='__main__':unittest.main()
