from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class ImpostBridge(unittest.TestCase):
 def test_bounded_wall_owned_geometry(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  block=s.split('// v2.125: bounded wall-to-vault impost bridge')[1].split('// v2.118:')[0]
  for x in ('panelHigh>archivoltApex+.32','std::min(panelHigh-.18,archivoltApex+.19)','frameFace+inward*.072','bridgeZ>seatZ+.095','innerX>.10','segment(outer,bridgeZ,inner,seatZ,.058)'):
   self.assertIn(x,block)
  self.assertNotIn('wallQuad(',block)
 def test_version(self):
  self.assertGreaterEqual(tuple(map(int,(ROOT/'VERSION').read_text().strip().split('.'))),(2,125,0))
if __name__=='__main__':unittest.main()
