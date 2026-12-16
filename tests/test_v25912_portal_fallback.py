from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class PortalFallback(unittest.TestCase):
 def test_collapsed_portal_respects_door_ownership(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  start=s.index('if(lowerA>=upper||lowerB>=upper){')
  end=s.index('continue;',start)
  branch=s[start:end]
  self.assertIn('!isDoorWall(i,wallIndex,game.doors)',branch)
  self.assertIn('sectorArchitectureDiagnostic!=2',branch)
  self.assertIn('wallQuad(a,b,fa,fb,r.ceil,r.ceil,wall.material,art)',branch)
 def test_legacy_portal_contract_tracks_current_version(self):
  s=(ROOT/'tests/test_v2594_portal_ownership.py').read_text()
  # Verify the actual portal regression contract rather than requiring a
  # particular implementation detail (such as importing re) in another test.
  self.assertIn("if(wall.neighbor>=0 && int(i)<wall.neighbor)",s)
  self.assertIn("if(high<=std::min(bottom0,bottom1)+.01)continue;",s)
  self.assertIn("sectorBuildIdentity=RETRO_FPS_IDENTITY",s)
  self.assertNotIn("'RETRO FPS FACTORY 2.59.6'",s)
 def test_gate_has_unique_test_reporting(self):
  s=(ROOT/'tools/quality_gate.py').read_text()
  self.assertRegex(s,r'test_files\s*=\s*list\(dict\.fromkeys\(test_files(?:\s*\+\s*\[[^\n]*\])?\)\)')
  self.assertIn('test_v25912_portal_fallback.py',s)
if __name__=='__main__':unittest.main()
