"""Regression tests for real screenshot evidence (no simulated image approvals)."""
import importlib.util
from pathlib import Path
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('cathedral_visual_evidence',ROOT/'tools/cathedral_visual_evidence.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)

class VisualEvidenceTests(unittest.TestCase):
 def test_exact_eight_fixed_views(self):
  self.assertEqual(len(m.NAMES),8)
  self.assertEqual(len(set(m.NAMES)),8)
 def test_missing_screenshots_cannot_pass(self):
  with tempfile.TemporaryDirectory() as temp:
   self.assertNotEqual(m.run(Path(temp)),0)
 def test_gallery_produces_real_bmp(self):
  with tempfile.TemporaryDirectory() as temp:
   p=Path(temp)/'sheet.bmp'
   m.gallery([(1,1,[b'\x00\x00\x00'])]*8,p)
   self.assertEqual(p.read_bytes()[:2],b'BM')
   self.assertEqual(m.read_bmp(p)[:2],(1280,360))
 def test_package_includes_visual_evidence(self):
  self.assertIn('cathedral_visual_contact_sheet.bmp',(ROOT/'tools/package_cathedral_reports.py').read_text())
 def test_windows_capture_invokes_gallery(self):
  self.assertIn('cathedral_visual_evidence.py',(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text())

if __name__=='__main__': unittest.main()
