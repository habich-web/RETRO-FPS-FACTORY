import csv, tempfile, unittest
from pathlib import Path
from summarize_fps_benchmark import summarize
FIELDS=['elapsed_s','frames','average_fps','average_frame_ms','max_frame_ms','frames_over_33ms','frames_over_50ms']
class FpsSummaryTests(unittest.TestCase):
 def write_csv(self,rows):
  tmp=tempfile.TemporaryDirectory(); path=Path(tmp.name)/'fps.csv'
  with path.open('w',newline='',encoding='utf-8') as stream:
   writer=csv.DictWriter(stream,fieldnames=FIELDS); writer.writeheader(); writer.writerows(rows)
  return tmp,path
 def rows(self):
  return [dict(elapsed_s=5,frames=300,average_fps=60-i,average_frame_ms=16.7,max_frame_ms=40+i,frames_over_33ms=2,frames_over_50ms=1) for i in range(5)]
 def test_summary_reports_weighted_average_and_slow_frames(self):
  tmp,path=self.write_csv(self.rows())
  with tmp: result=summarize(path)
  self.assertEqual(result['weighted_average_fps'],60); self.assertEqual(result['frames'],1500)
  self.assertEqual(result['frames_over_33ms'],10); self.assertIsNone(result['one_percent_low_fps'])
 def test_rejects_impossible_slow_frame_counters(self):
  rows=self.rows(); rows[0]['frames_over_50ms']=4; tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'slow-frame counters'): summarize(path)
 def test_requires_full_duration(self):
  tmp,path=self.write_csv(self.rows()[:4])
  with tmp:
   with self.assertRaises(ValueError): summarize(path)
if __name__=='__main__': unittest.main()
