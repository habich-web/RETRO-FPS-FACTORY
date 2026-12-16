from pathlib import Path
import unittest, importlib.util, json, zipfile, tempfile
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("capture_gate",ROOT/"tools/cathedral_capture_gate.py")
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
class CaptureGateTests(unittest.TestCase):
 def test_complete_but_unverified(self):
  with tempfile.TemporaryDirectory() as td:
   p=Path(td)/"sample.zip"
   with zipfile.ZipFile(p,"w") as z:
    for name, data in {
     "cathedral_release_gate.json":{"views_expected":10,"views_captured":10,"warnings":[],"mean_green_percent":0.017},
     "cathedral_green_owner_attribution.json":{"views":[{"normal":"view.bmp"}]},
     "cathedral_flat_wall_comparison.json":{"changed_percent":64.546}}.items():
     z.writestr("cathedral_visual/"+name,json.dumps(data))
   result=module.assess(p)
   self.assertTrue(all(result["checks"].values()))
   self.assertFalse(result["release_ready"])
   self.assertEqual(result["visual_quality"],"NOT_VERIFIED")
 def test_version(self):self.assertEqual((ROOT/"VERSION").read_text().strip(),"2.409.0")
