import csv,importlib.util,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("wall_analysis",ROOT/"tools/analyze_wall_surfaces.py")
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
class WallProvenanceTests(unittest.TestCase):
 def test_real_wall_indices_and_safe_door_neighbors(self):
  source=(ROOT/"engine/src/sector_demo.cpp").read_text()
  self.assertIn('WallAuditScope wallOwner(static_cast<int>(index),static_cast<int>(j),wall.neighbor',source)
  self.assertIn('WallAuditScope wallOwner(static_cast<int>(index),static_cast<int>(wi),wall.neighbor',source)
  self.assertIn('static_cast<size_t>(otherIndex)>=w.rooms.size()',source)
 def test_rank_unique_geometry_not_frames(self):
  with tempfile.TemporaryDirectory() as d:
   path=Path(d)/"audit.csv"
   with path.open("w",newline="") as f:
    w=csv.writer(f);w.writerow('room wall neighbor role ax ay bx by low_a low_b high_a high_b material width max_height'.split())
    row=[1,2,-1,'architectural_decoration',0,0,3,0,0,0,5,5,1,3,5]
    w.writerow(row);w.writerow(row)
    w.writerow([1,3,-1,'architectural_decoration',0,0,1,0,0,0,'nan',3,1,1,3])
   r=module.analyze(path)
   self.assertEqual(r['rows'],3);self.assertEqual(r['unique_surfaces'],1);self.assertEqual(r['invalid_rows'],1)
   self.assertEqual(len(r['large_surface_candidates']),1)
   self.assertEqual(r['large_surface_candidates'][0]['wall'],'2')
 def test_invalid_header_rejected(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/'bad.csv';p.write_text('room,wall\n1,2\n')
   with self.assertRaises(ValueError):module.analyze(p)
if __name__=='__main__':unittest.main()
