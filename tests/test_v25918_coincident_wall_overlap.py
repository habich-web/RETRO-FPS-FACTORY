import csv,importlib.util,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("audit",ROOT/"tools/analyze_wall_surfaces.py")
audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(audit)
FIELDS="room wall neighbor role ax ay bx by low_a low_b high_a high_b material width max_height".split()
def row(neighbor,ax=0,bx=3,low=0,high=4):
 return dict(room=1,wall=2,neighbor=neighbor,role="sector_wall_or_portal",ax=ax,ay=0,bx=bx,by=0,low_a=low,low_b=low,high_a=high,high_b=high,material=1,width=abs(bx-ax),max_height=high-low)
def analyze(rows):
 with tempfile.TemporaryDirectory() as d:
  p=Path(d)/"x.csv"
  with p.open("w",newline="") as f:
   w=csv.DictWriter(f,fieldnames=FIELDS);w.writeheader();w.writerows(rows)
  return audit.analyze(p)
class TestOverlap(unittest.TestCase):
 def test_coincident_wall_detected(self):
  r=analyze([row(2),row(-1)])
  self.assertEqual(r["coincident_portal_solid_overlap_count"],1)
  self.assertEqual(r["coincident_portal_solid_overlaps"][0]["vertical_overlap"],4)
 def test_reversed_endpoints_detected(self):
  self.assertEqual(analyze([row(2),row(-1,ax=3,bx=0)])["coincident_portal_solid_overlap_count"],1)
 def test_disjoint_height_not_flagged(self):
  self.assertEqual(analyze([row(2,low=0,high=2),row(-1,low=3,high=5)])["coincident_portal_solid_overlap_count"],0)
 def test_parallel_offset_not_flagged(self):
  self.assertEqual(analyze([row(2),row(-1,ax=.1,bx=3.1)])["coincident_portal_solid_overlap_count"],0)
if __name__=="__main__":unittest.main()
