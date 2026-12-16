from pathlib import Path
import unittest
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class PortalStepOwner(unittest.TestCase):
 def test_one_owner(self):self.assertIn('const bool ownsFlatPortalStep=i<static_cast<size_t>(resolvedWallNeighbor);',S)
 def test_guarded_emission(self):self.assertIn('if(matchedPhysicalPortal && portalApertureFitsCeiling &&\n    ownsFlatPortalStep &&',S)
 def test_both_faces_retained(self):self.assertIn('wallQuad(b+offset,a+offset,courseBottom,courseBottom,',S)
 def test_unique_reciprocal_required(self):self.assertIn('matchedPhysicalPortalCount==1 && matchedPortalEnvelope',S)
