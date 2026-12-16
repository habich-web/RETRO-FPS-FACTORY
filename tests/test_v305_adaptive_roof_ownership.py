from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
class Ownership(unittest.TestCase):
 def test_adaptive_owner_validates_polygon(self):
  b=S.split('bool roomUsesAdaptiveVault(',1)[1].split('sector::V roomFacingNormal',1)[0]
  for token in ('signedArea','footprintArea','orientation(a,b,c)','orientation(c,d,a)','return false;'):
   self.assertIn(token,b)
 def test_planar_fallback_ownership(self):
  self.assertIn('if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;',S)
if __name__=="__main__":unittest.main()
