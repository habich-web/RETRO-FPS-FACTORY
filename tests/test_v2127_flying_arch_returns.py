from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class FlyingArchReturns(unittest.TestCase):
 def test_open_bounded_returns(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  b=s.split('// v2.127: paired masonry flying-arch returns')[1].split('// v2.118:')[0]
  for x in ('std::min(panelHigh-.10,archivoltApex+.24)','capZ>seatZ+.30','segment(outer,seatZ,inner,capZ-.085,.091)','segment(inner,capZ-.085,crown,capZ,.060)'):
   self.assertIn(x,b)
  self.assertIn('const bool flyingArchReturns = !majorVaultLoadPath',s)
  self.assertIn('frameHalf>.85',s.split('// v2.129:')[1].split('// v2.125:')[0])
  self.assertNotIn('wallQuad(',b)
  self.assertNotIn('GL_TRIANGLES',b)
 def test_version(self):
  self.assertGreaterEqual(tuple(map(int,(ROOT/'VERSION').read_text().strip().split('.'))),(2,120,0))
if __name__=='__main__':unittest.main()
