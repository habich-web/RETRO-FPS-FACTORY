#!/usr/bin/env python3
"""Check release identity and executable before cathedral capture."""
import argparse,subprocess,json,hashlib
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--reports',type=Path,required=True);a=p.parse_args()
root=Path(__file__).resolve().parents[1];expected='RETRO FPS FACTORY '+(root/'VERSION').read_text().strip()
a.reports.mkdir(parents=True,exist_ok=True)
result={'expected_identity':expected,'status':'FAIL','reason':None}
try:
 exe=a.exe.resolve()
 if not exe.is_file():raise FileNotFoundError(str(exe))
 proc=subprocess.run([str(exe),'--version'],capture_output=True,text=True,timeout=15)
 result.update(returncode=proc.returncode,actual_identity=proc.stdout.strip(),executable_sha256=hashlib.sha256(exe.read_bytes()).hexdigest())
 if proc.returncode:raise RuntimeError('version command returned '+str(proc.returncode)+': '+proc.stderr[-300:])
 if proc.stdout.strip()!=expected:raise RuntimeError('stale executable identity; rebuild required')
 result['status']='PASS'
except (OSError,subprocess.TimeoutExpired,RuntimeError) as e:result['reason']=str(e)
(a.reports/'cathedral_capture_preflight.json').write_text(json.dumps(result,indent=2)+'\n')
print('CATHEDRAL PREFLIGHT:',result['status'],result['reason'] or expected)
raise SystemExit(0 if result['status']=='PASS' else 1)
