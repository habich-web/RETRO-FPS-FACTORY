import pathlib, unittest
SRC=(pathlib.Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
class ThresholdInputSafety(unittest.TestCase):
 def test_invalid_door_edges_rejected_before_storage(self):
  start=SRC.index('const sector::V edgeDelta=edge.b-edge.a;')
  end=SRC.index('cathedralThresholdEdges.push_back',start)
  block=SRC[start:end]
  for fragment in ('std::isfinite(edge.a.x)','std::isfinite(edge.a.y)',
                   'std::isfinite(edge.b.x)','std::isfinite(edge.b.y)',
                   'std::isfinite(edgeLength2)','edgeLength2<1e-8'):
   self.assertIn(fragment,block)
 def test_material_override_still_local_and_bounded(self):
  self.assertIn('length2>25.0',SRC)
  self.assertIn('return touchesDoorway &&',SRC)
  self.assertIn('struct PortalMasonryScope',SRC)
if __name__=='__main__': unittest.main()
