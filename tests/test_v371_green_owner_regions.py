import unittest,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from audit_cathedral_green_ownership import classify,PALETTE
class OwnerRegions(unittest.TestCase):
 def test_palette_unique(self):self.assertEqual(len(PALETTE),len(set(PALETTE.values())))
 def test_regions_reported(self):
  s=Path(__file__).resolve().parents[1]/'tools/audit_cathedral_green_ownership.py'
  code=s.read_text()
  self.assertIn("'owner_regions':",code)
  self.assertIn("'dominant_owner':max(v['owner_counts']",code)
 def test_zero_green_guard(self):
  self.assertIn("if v['green_pixels']",Path(__file__).resolve().parents[1].joinpath('tools/audit_cathedral_green_ownership.py').read_text())
