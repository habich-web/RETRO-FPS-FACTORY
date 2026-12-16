from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class AdaptiveTrim(unittest.TestCase):
 def test_reciprocal_owner(self):self.assertIn('back.neighbor!=static_cast<int>(index)',S)
 def test_unique_match(self):self.assertIn('reciprocalCount!=1 || !physicalFullHeightPortal',S)
 def test_aperture_consistency(self):self.assertIn('std::abs(boundary.sill-back.sill)<=.04',S)
 def test_rejection_diagnostic(self):self.assertIn('ADAPTIVE_VAULT_FULL_HEIGHT_TRIM_REJECTED:',S)
