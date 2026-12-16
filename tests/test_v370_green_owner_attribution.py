from pathlib import Path
import sys,unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from audit_cathedral_green_ownership import is_green,OWNER_BY_RGB
class GreenOwnerAttribution(unittest.TestCase):
 def test_green_detected(self):self.assertTrue(is_green(20,140,35))
 def test_neutral_stone_not_green(self):self.assertFalse(is_green(110,112,108))
 def test_dark_pixels_not_green(self):self.assertFalse(is_green(5,12,3))
 def test_owner_classes(self):self.assertEqual(OWNER_BY_RGB[(245,55,45)],'wall')
 def test_capture_wired(self):self.assertIn('audit_cathedral_green_ownership.py',(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text())
 def test_package_wired(self):self.assertIn('cathedral_green_owner_attribution.json',(ROOT/'tools/package_cathedral_reports.py').read_text())
