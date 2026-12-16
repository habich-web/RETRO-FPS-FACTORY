from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
T=S[S.index('// v2.59.317: real upper portal masonry'):S.index('// v2.83: render the same validated neighbor')]
class FlatPortalReciprocity(unittest.TestCase):
 def test_real_reciprocal_only(self):self.assertIn('if(back.neighbor!=int(i))continue;',T)
 def test_unique_match(self):self.assertIn('matchedPhysicalPortalCount==1 && matchedPortalEnvelope',T)
 def test_full_height_equivalence(self):self.assertIn('(wall.lintel<=0.0 && back.lintel<=0.0)',T)
 def test_sill_consistency(self):self.assertIn('std::abs(wall.sill-back.sill)<=.04',T)
 def test_rejection_diagnostics(self):self.assertIn('FLAT_PORTAL_STEP_REJECTED:',T)
