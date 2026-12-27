import csv, json, subprocess, sys, tempfile, unittest
from pathlib import Path
from summarize_fps_benchmark import summarize
FIELDS=['elapsed_s','frames','average_fps','average_frame_ms','max_frame_ms','frames_over_33ms','frames_over_50ms','average_render_submit_ms','average_swap_wait_ms','max_render_submit_ms','average_gl_submissions','max_gl_submissions','average_architectural_primitives','max_architectural_primitives']
class FpsSummaryTests(unittest.TestCase):
 def write_csv(self,rows):
  tmp=tempfile.TemporaryDirectory(); path=Path(tmp.name)/'fps.csv'
  with path.open('w',newline='',encoding='utf-8') as stream:
   writer=csv.DictWriter(stream,fieldnames=FIELDS); writer.writeheader(); writer.writerows(rows)
  return tmp,path
 def rows(self):
  return [dict(elapsed_s=5,frames=300,average_fps=60,average_frame_ms=16+i,max_frame_ms=24+i,frames_over_33ms=i,frames_over_50ms=0,average_render_submit_ms=1+i,average_swap_wait_ms=2,max_render_submit_ms=3+i,average_gl_submissions=100+i,max_gl_submissions=120+i,average_architectural_primitives=500+i,max_architectural_primitives=600+i) for i in range(5)]
 def test_summary_uses_recorded_fields_and_weighted_average(self):
  tmp,path=self.write_csv(self.rows())
  with tmp: result=summarize(path)
  self.assertEqual(result['weighted_average_fps'],60)
  self.assertEqual(result['frames'],1500)
  self.assertEqual(result['average_render_submit_ms'],3)
  self.assertEqual(result['average_frame_ms'],18)
  self.assertEqual(result['average_swap_wait_ms'],2)
  self.assertIsNone(result['one_percent_low_fps'])
  self.assertEqual(result['max_frame_ms'],28)
  self.assertEqual(result['frames_over_33ms'],10)
  self.assertEqual(result['frames_over_50ms'],0)
  self.assertEqual(result['max_render_submit_ms'],7)
  self.assertEqual(result['average_gl_submissions_per_frame'],102)
  self.assertEqual(result['max_gl_submissions_per_frame'],124)
  self.assertEqual(result['average_architectural_primitives_per_frame'],502)
  self.assertEqual(result['max_architectural_primitives_per_frame'],604)
 def test_unequal_windows_sum_events_but_weight_frame_averages(self):
  rows=self.rows()
  rows[-1].update(frames=150,average_fps=30,frames_over_33ms=8,frames_over_50ms=3,max_frame_ms=65)
  tmp,path=self.write_csv(rows)
  with tmp: result=summarize(path)
  self.assertEqual(result['frames_over_33ms'],14)
  self.assertEqual(result['frames_over_50ms'],3)
  self.assertEqual(result['average_render_submit_ms'],2.778)
  self.assertEqual(result['average_gl_submissions_per_frame'],101.778)
 def test_cli_writes_parseable_json_file(self):
  tmp,path=self.write_csv(self.rows())
  with tmp:
   output=path.with_name('summary.json')
   run=subprocess.run([sys.executable,str(Path(__file__).resolve().parents[1]/'tools'/'summarize_fps_benchmark.py'),str(path),'--json-output',str(output)],capture_output=True,text=True,check=True)
   self.assertEqual(json.loads(output.read_text(encoding='utf-8')),json.loads(run.stdout))
   self.assertEqual(output.read_text(encoding='utf-8')[-1], '\n')
 def test_legacy_csv_remains_supported(self):
  legacy_fields=['elapsed_s','frames','average_fps','average_render_submit_ms','average_swap_wait_ms']
  tmp=tempfile.TemporaryDirectory(); path=Path(tmp.name)/'legacy.csv'
  with path.open('w',newline='',encoding='utf-8') as stream:
   writer=csv.DictWriter(stream,fieldnames=legacy_fields); writer.writeheader()
   writer.writerows([dict(elapsed_s=5,frames=300,average_fps=60,average_render_submit_ms=1,average_swap_wait_ms=2) for _ in range(5)])
  with tmp:
   result=summarize(path)
   self.assertEqual(result['weighted_average_fps'],60)
   self.assertIsNone(result['average_frame_ms'])
   self.assertIsNone(result['max_frame_ms'])
 def test_rejects_partial_extended_schema(self):
  rows=self.rows()
  tmp=tempfile.TemporaryDirectory(); path=Path(tmp.name)/'partial.csv'
  partial_fields=FIELDS[:-1]
  with path.open('w',newline='',encoding='utf-8') as stream:
   writer=csv.DictWriter(stream,fieldnames=partial_fields); writer.writeheader()
   writer.writerows([{key:row[key] for key in partial_fields} for row in rows])
  with tmp:
   with self.assertRaisesRegex(ValueError,'incomplete extended renderer metrics'): summarize(path)
 def test_rejects_inconsistent_slow_frame_counts(self):
  rows=self.rows(); rows[0]['frames_over_50ms']=2; rows[0]['frames_over_33ms']=1
  tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'slow-frame counts'): summarize(path)
 def test_rejects_maximum_frame_time_below_average(self):
  rows=self.rows(); rows[0]['max_frame_ms']=rows[0]['average_frame_ms']-1
  tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'maximum frame time'): summarize(path)
 def test_rejects_negative_slow_frame_count(self):
  rows=self.rows(); rows[0]['frames_over_33ms']=-1
  tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'invalid extended renderer metric'): summarize(path)
 def test_rejects_fractional_maximum_submission_count(self):
  rows=self.rows(); rows[0]['max_gl_submissions']=120.5
  tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'counts must be integers'): summarize(path)
 def test_rejects_negative_renderer_timing(self):
  rows=self.rows(); rows[0]['average_swap_wait_ms']=-1; tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'negative renderer timing'): summarize(path)
 def test_requires_full_duration(self):
  tmp,path=self.write_csv(self.rows()[:4])
  with tmp:
   with self.assertRaises(ValueError): summarize(path)
 def test_rejects_duplicate_or_blank_headers_and_ragged_rows(self):
  for mutation in ('duplicate','blank','extra','missing'):
   tmp,path=self.write_csv(self.rows())
   with tmp, self.subTest(mutation=mutation):
    lines=path.read_text().splitlines()
    if mutation=='duplicate':
     lines[0]+=',frames'
     lines[1:]=[row+',300' for row in lines[1:]]
    elif mutation=='blank':
     lines[0]+=','
     lines[1:]=[row+',0' for row in lines[1:]]
    elif mutation=='extra':
     lines[1]+=',99'
    else:
     lines[1]=lines[1].rsplit(',',1)[0]
    path.write_text('\n'.join(lines)+'\n')
    with self.assertRaises(ValueError): summarize(path)
 def test_rejects_renderer_maxima_below_averages(self):
  for key in ('max_gl_submissions','max_architectural_primitives'):
   rows=self.rows(); rows[0][key]=1
   tmp,path=self.write_csv(rows)
   with tmp,self.subTest(key=key):
    with self.assertRaisesRegex(ValueError,'maximum renderer count'): summarize(path)
 def test_rejects_nonfinite_derived_aggregates(self):
  for change in (dict(elapsed_s=1e308,average_fps=3e-306),dict(average_render_submit_ms=1e308,max_render_submit_ms=1e308)):
   rows=[dict(row,**change) for row in self.rows()]
   tmp,path=self.write_csv(rows)
   with tmp,self.subTest(change=change):
    with self.assertRaises(ValueError): summarize(path)
 def test_rejects_excessive_windows(self):
  tmp,path=self.write_csv([self.rows()[0]]*10001)
  with tmp:
   with self.assertRaisesRegex(ValueError,'too many benchmark windows'): summarize(path)
 def test_rejects_fps_inconsistent_with_count_and_duration(self):
  rows=self.rows(); rows[0]['average_fps']=9000
  tmp,path=self.write_csv(rows)
  with tmp:
   with self.assertRaisesRegex(ValueError,'FPS does not match'): summarize(path)
 def test_accepts_cpp_six_significant_digit_rounding(self):
  rows=self.rows()
  for row in rows:
   seconds=5.123456789
   row['elapsed_s']=float(format(seconds,'.6g'))
   row['average_fps']=float(format(row['frames']/seconds,'.6g'))
  tmp,path=self.write_csv(rows)
  with tmp: self.assertEqual(summarize(path)['frames'],1500)
if __name__=='__main__': unittest.main()
