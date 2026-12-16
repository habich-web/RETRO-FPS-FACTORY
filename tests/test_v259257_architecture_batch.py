"""Batch guard: native polygonal assembly safety and telemetry."""
import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
S=(ROOT/'engine/src/sector_demo.cpp').read_text()
class ArchitectureBatch(unittest.TestCase):
 def test_crown_bounds(self):
  self.assertRegex(S,r'archRadius=(?:\.43|\.90)')
  self.assertRegex(S,r'archTop=archBottom\+(?:\.50|\.62)')
 def test_no_center_bypass(self):
  self.assertNotIn('previous.center.x==c.x && previous.center.y==c.y',S)
  self.assertIn('if(family!=2)',S)
 def test_atomic_and_clearance(self):
  self.assertIn('if(assemblySafe)',S)
  self.assertIn('architecture::invalidOverlap(pieces[0],pieces[1],.0)',S)
  self.assertIn('doorwayRejected',S)
 def test_submission_metrics(self):
  self.assertIn('support_blocks=%u crown_blocks=%u',S)
if __name__=='__main__':unittest.main()
