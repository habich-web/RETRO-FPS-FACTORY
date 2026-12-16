from pathlib import Path
import sys, tempfile, json
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
from package_cathedral_reports import quality_gate_summary, current_quality_gate
with tempfile.TemporaryDirectory() as td:
 p=Path(td)
 assert quality_gate_summary(p)['available'] is False
 (p/current_quality_gate(p)).write_text(json.dumps({'summary':{'passed':52,'failed':1},'checks':[{'name':'bad-check','status':'FAIL'}]}))
 result=quality_gate_summary(p)
 assert result['summary']['failed']==1 and result['failed_checks']==['bad-check']
print('PASS v2.59.53 current gate summary and failed check extraction')
