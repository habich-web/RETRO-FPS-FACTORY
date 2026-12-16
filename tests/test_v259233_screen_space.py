import sys, unittest, tempfile, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from cathedral_screen_space_audit import measure,run
class ScreenSpaceAuditTest(unittest.TestCase):
 def test_synthetic_bmp(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)/'test.bmp';w,h=4,6;stride=12;raw=bytes([0,0,0]*4)*6
   header=bytearray(54);struct.pack_into('<2sIHHI',header,0,b'BM',54+len(raw),0,0,54);struct.pack_into('<IiiHHIIiiII',header,14,40,w,h,1,24,0,len(raw),2835,2835,0,0)
   p.write_bytes(header+raw);result=measure(p)
   self.assertEqual(result['upper_band_dark_fraction'],1.0)
   self.assertEqual(result['upper_band_pale_fraction'],0.0)
 def test_pipeline_wiring(self):
  self.assertIn('cathedral_screen_space_audit.py',(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text())
  self.assertIn('cathedral_screen_space_audit.json',(ROOT/'tools/package_cathedral_reports.py').read_text())
if __name__=='__main__':unittest.main()
