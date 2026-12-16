import unittest
from pathlib import Path

src=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class VaultSeamIsolation(unittest.TestCase):
 def test_vault_masonry_respects_f13_and_architecture_isolation(self):
  start=src.index('// v2.73: F13 must suppress upper wall masonry')
  end=src.index('// v2.59.317:',start)
  code=src[start:end]
  self.assertIn('if(sectorVaultSeamsVisible && sectorSolidWallsVisible &&',code)
  self.assertIn('sectorArchitectureDiagnostic!=2 && reciprocal',code)
  self.assertIn('emitSeam(p0,p1,z0,z1)',code)
 def test_portal_seam_has_single_owner_and_indoor_constraint(self):
  start=src.index('// v2.36: cap the space above adjacent vaulted rooms')
  end=src.index('// v2.59.317:',start)
  code=src[start:end]
  self.assertIn('int(i)<wall.neighbor',code)
  self.assertIn('!r.outdoor && !other.outdoor',code)
  self.assertIn('reciprocal',code)
if __name__=='__main__': unittest.main()
