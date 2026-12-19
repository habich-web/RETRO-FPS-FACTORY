import csv, tempfile, unittest
from pathlib import Path
from summarize_fps_benchmark import summarize
FIELDS=['elapsed_s','frames','average_fps','average_render_submit_ms','average_swap_wait_ms']
class FpsSummaryTests(unittest.TestCase):
 def write_csv(self,rows):
  tmp=tempfile.TemporaryDirectory(); path=Path(tmp.name)/'fps.csv'
  with path.open('w',newline='',encoding='utf-8') as stream:
   writer=csv.DictWriter(stream,fieldnames=FIELDS); writer.writeheader(); writer.writerows(rows)
  return tmp,path
 def rows(self):
  return [dict(elapsed_s=5,frames=300,average_fps=60-i,average_render_submit_ms=1+i,average_swap_wait_ms=2) for i in range(5)]
 def test_summary_uses_recorded_fields_and_weighted_average(self):
  tmp,path=self.write_csv(self.rows())
  with tmp: result=summarize(path)
  self.assertEqual(result['weighted_average_fps'],60)
  self.assertEqual(result['frames'],1500)
  self.assertEqual(result['average_render_submit_ms'],3)
  self.assertIsNone(result['one_percent_low_fps'])
  self.assertIsNone(result['max_frame_ms'])
 def test_rejects_negative_renderer_timing(self):
  rows=self.rows(); rows[0]['average_swap_wait_ms']=-1; tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'negative renderer timing'): summarize(path)
 def test_requires_full_duration(self):
  tmp,path=self.write_csv(self.rows()[:4])
  with tmp:
   with self.assertRaises(ValueError): summarize(path)
if __name__=='__main__': unittest.main()
