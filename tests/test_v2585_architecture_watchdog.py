from pathlib import Path
import subprocess,sys,json
root=Path(__file__).resolve().parents[1]
p=subprocess.run([sys.executable,str(root/'tools/architecture_self_validation.py')],cwd=root,capture_output=True,text=True)
assert p.returncode==0,p.stdout+p.stderr
report=root/('reports/architecture_self_validation_v'+(root/'VERSION').read_text().strip().replace('.','_')+'.json')
r=json.loads(report.read_text())
assert r['release']==(root/'VERSION').read_text().strip()
assert r['behavior_checks_passed']
assert all(r['behavior_checks'].values())
assert not r['errors']
assert 'source_checks' not in r
assert r['visual_approval']=='BLOCKED'
print('PASS: release-aware architecture diagnostics and explicit unverified visual defects')
