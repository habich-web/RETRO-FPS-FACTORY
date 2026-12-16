import csv, importlib.util, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("wall_audit",ROOT/"tools/analyze_wall_surfaces.py")
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
FIELDS="room wall neighbor role ax ay bx by low_a low_b high_a high_b material width max_height".split()
class TestPortalRanking(unittest.TestCase):
 def test_portal_surface_ranks_above_larger_solid_wall(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/"surfaces.csv"
   with p.open("w",newline="") as f:
    w=csv.DictWriter(f,fieldnames=FIELDS);w.writeheader()
    for neighbor,width,role in [(-1,10,"sector_wall_or_portal"),(2,2,"sector_wall_or_portal")]:
     w.writerow(dict(room=1,wall=3,neighbor=neighbor,role=role,ax=0,ay=0,bx=width,by=0,low_a=0,low_b=0,high_a=4,high_b=4,material=1,width=width,max_height=4))
   report=m.analyze(p)
   self.assertEqual(report["possible_portal_obstruction_count"],1)
   self.assertEqual(report["large_surface_candidates"][0]["neighbor"],"2")
   self.assertTrue(report["large_surface_candidates"][0]["possible_portal_obstruction"])
 def test_invalid_neighbor_does_not_crash(self):
  with tempfile.TemporaryDirectory() as d:
   p=Path(d)/"surfaces.csv"
   with p.open("w",newline="") as f:
    w=csv.DictWriter(f,fieldnames=FIELDS);w.writeheader();w.writerow(dict(room=1,wall=3,neighbor="bad",role="sector_wall_or_portal",ax=0,ay=0,bx=2,by=0,low_a=0,low_b=0,high_a=4,high_b=4,material=1,width=2,max_height=4))
   with self.assertRaisesRegex(ValueError,"No valid renderer wall surfaces"):m.analyze(p)
if __name__=="__main__":unittest.main()
