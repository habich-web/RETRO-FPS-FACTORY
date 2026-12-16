from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class VaultLattice(unittest.TestCase):
 def test_bounded_open_braces(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  block=s.split('// v2.126: vaulted arcade shoulder lattice')[1].split('// v2.118:')[0]
  for token in ('std::min(topLimit,archivoltApex+.16)','crownZ>footZ+.22','outerX>.35','segment(pier,footZ,mid,crownZ-.09,.080)','segment(mid,crownZ-.09,latticeFace,crownZ,.058)'):
   self.assertIn(token,block)
  self.assertNotIn('wallQuad(',block)
 def test_version(self):
  self.assertGreaterEqual(tuple(map(int,(ROOT/'VERSION').read_text().strip().split('.'))),(2,126,0))
if __name__=='__main__':unittest.main()
