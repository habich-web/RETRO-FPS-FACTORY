import csv,sys,tempfile,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from analyze_wall_surfaces import aperture_overlaps

class ApertureTest(unittest.TestCase):
 def test_real_overlap_and_jamb_filter(self):
  with tempfile.TemporaryDirectory() as temp:
   wall=Path(temp)/'walls.csv';door=Path(temp)/'doors.csv'
   with door.open('w',newline='') as f:
    w=csv.writer(f);w.writerow('room wall other_room ax ay bx by floor top'.split());w.writerow([1,2,3,0,0,4,0,0,2.4])
   with wall.open('w',newline='') as f:
    w=csv.writer(f);w.writerow('room wall neighbor role ax ay bx by low_a low_b high_a high_b material width max_height'.split())
    w.writerow([1,2,3,'sector_wall_or_portal',0,0,4,0,0,0,3,3,6,4,3])
    w.writerow([1,2,3,'door_header_or_frame',0,0,4,0,2.29,2.29,2.4,2.4,1,4,.11])
    w.writerow([1,2,3,'door_header_or_frame',0,0,.09,0,0,0,2.4,2.4,1,.09,2.4])
   hits=aperture_overlaps(wall,door)
   self.assertEqual(len(hits),1)
   self.assertGreater(hits[0]['area_estimate'],7)
if __name__=='__main__':unittest.main()
