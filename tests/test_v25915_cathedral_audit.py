import unittest,tempfile,csv
from pathlib import Path
import importlib.util
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('audit',ROOT/'tools/analyze_wall_surfaces.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
class AuditWorkflowTests(unittest.TestCase):
 def test_cathedral_runner_records_and_analyzes_actual_runtime_geometry(self):
  s=(ROOT/'tools/commands/TEST_CATHEDRAL.bat').read_text()
  for token in ('RETRO_FPS_WALL_AUDIT=1','--seed 18484','cathedral_wall_surfaces_seed18484.csv','analyze_wall_surfaces.py','cathedral_wall_candidates_seed18484.json'):
   self.assertIn(token,s)
  self.assertLess(s.index('RETRO_FPS_WALL_AUDIT=1'),s.index('--seed 18484 --capture'))
 def test_rank_counts_and_unowned_are_explicit(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t)/'test.csv'
   with p.open('w',newline='') as f:
    w=csv.writer(f);w.writerow('room wall neighbor role ax ay bx by low_a low_b high_a high_b material width max_height'.split())
    w.writerow([1,2,-1,'sector_wall_or_portal',0,0,2,0,0,0,4,4,1,2,4]);w.writerow([-1,-1,-1,'unclassified',0,0,3,0,0,0,4,4,1,3,4])
   result=m.analyze(p)
   self.assertEqual(result['candidate_count_total'],2)
   self.assertEqual(result['suspicious_unowned'],1)
   self.assertEqual(result['candidate_roles']['unclassified'],1)
 def test_quality_gate_requires_workflow_regression(self):
  self.assertIn('test_v25915_cathedral_audit.py',(ROOT/'tools/quality_gate.py').read_text())
if __name__=='__main__':unittest.main()
