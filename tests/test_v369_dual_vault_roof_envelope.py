from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class DualVaultRoofEnvelope(unittest.TestCase):
 def test_both_roof_types_sample_actual_envelope(self):
  self.assertIn('const double topLeft=upperAt(q0);',S)
  self.assertIn('const double topRight=upperAt(q1);',S)
 def test_clipped_endpoints_use_real_roof(self):
  self.assertIn('const double renderTop0=upperAt(c0);',S)
  self.assertIn('const double renderTop1=upperAt(c1);',S)
 def test_curvature_detection_both_types(self):
  self.assertIn('const double topMid=upperAt(pm);',S)
  self.assertIn('const double topCurveError=std::isfinite(topMid) ?',S)
 def test_portal_protection_retained(self):
  self.assertIn('const double seamLowerBound=std::max(seamFloor,portalTop);',S)
