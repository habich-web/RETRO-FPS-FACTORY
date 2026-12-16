from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class Release178Tests(unittest.TestCase):
 def test_wall_backing_precedes_architecture(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  self.assertLess(s.index('if(sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2'),s.index('architecture(ornamentRoom,roomIndex,art'))
 def test_depth_restored_and_polygon_offset_scoped(self):
  s=(ROOT/'engine/src/sector_demo.cpp').read_text()
  start=s.index('if(sectorOrnamentVisible){\n for(size_t roomIndex=')
  end=s.index('if(activeGeometryProbe())std::fprintf(stderr,"GEOMETRY_PROBE_DRAW',start)
  b=s[start:end]
  self.assertIn('glPolygonOffset(-1.f,-1.f)',b)
  self.assertIn('glDisable(GL_POLYGON_OFFSET_FILL)',b)
  self.assertIn('glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE)',b)
 def test_build_target_consolidation(self):
  s=(ROOT/'tools/build_msvc_cmd.bat').read_text()
  self.assertIn('sector_controls_tests sector_v0108_tests sector_v0109_tests sector_v0110_tests --parallel',s)
  self.assertEqual(s.count('"%CMAKE_EXE%" --build "%BUILD%" --config Release --target sector_v0108_tests'),0)
 def test_release_notes_not_in_root(self):
  self.assertFalse((ROOT/'RELEASE_2_59_177.md').exists())
  self.assertTrue((ROOT/'docs/RELEASE_2_59_177.md').exists())
if __name__=='__main__':unittest.main()
