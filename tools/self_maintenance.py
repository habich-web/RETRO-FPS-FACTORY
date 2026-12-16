#!/usr/bin/env python3
"""Conservative maintenance: content-addressed test results and allowlisted disposable cleanup."""
import hashlib,json,os,sys,time,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
STATE=ROOT/'.engine_state'; STATE.mkdir(exist_ok=True)
HISTORY=STATE/'test_history.json'

def digest(paths, extra=''):
 h=hashlib.sha256(extra.encode())
 for rel in sorted(set(paths)):
  p=ROOT/rel; h.update(rel.encode());h.update(b'\0')
  if not p.is_file(): h.update(b'MISSING')
  else:
   with p.open('rb') as f:
    for chunk in iter(lambda:f.read(1024*1024),b''):h.update(chunk)
 return h.hexdigest()

def load():
 try:
  data=json.loads(HISTORY.read_text(encoding='utf-8'))
  return data if isinstance(data,dict) and data.get('schema')==1 and isinstance(data.get('tests'),dict) else {'schema':1,'tests':{}}
 except (OSError,ValueError):return {'schema':1,'tests':{}}

def save(data):
 """Best-effort atomic cache persistence; cache failure must never abort tests.

 Windows scanners/indexers may transiently lock the destination of os.replace.
 Use a private temp file and bounded retries; if still locked, skip caching.
 """
 payload=json.dumps(data,indent=2,sort_keys=True)+'\n'
 tmp=None
 try:
  with tempfile.NamedTemporaryFile(mode='w',encoding='utf-8',dir=STATE,
                                   prefix='test_history_',suffix='.tmp',delete=False) as handle:
   tmp=Path(handle.name)
   handle.write(payload)
  for attempt in range(6):
   try:
    os.replace(tmp,HISTORY)
    return True
   except (PermissionError, OSError) as exc:
    if not isinstance(exc, PermissionError) and getattr(exc,'winerror',None) not in (5,32,33):
     raise
    if attempt < 5:time.sleep(0.08*(attempt+1))
  print('WARNING: test history cache is temporarily locked; tests continue without caching',file=sys.stderr)
  return False
 except OSError as exc:
  print(f'WARNING: test history cache unavailable ({exc}); tests continue without caching',file=sys.stderr)
  return False
 finally:
  if tmp is not None:
   try:tmp.unlink(missing_ok=True)
   except OSError:pass

def previous(name, fingerprint):
 e=load()['tests'].get(name)
 return bool(e and e.get('fingerprint')==fingerprint and e.get('status')=='PASS')

def store(name,fingerprint,status):
 data=load();data['tests'][name]={'fingerprint':fingerprint,'status':status,'timestamp_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime())};save(data)

def cleanup():
 """Only our known disposable scratch files; never remove sources, builds, logs or user files."""
 candidates=[STATE/'test_history.tmp']
 removed=[]
 for p in candidates:
  if p.is_file() and not p.is_symlink():
   p.unlink();removed.append(str(p.relative_to(ROOT)))
 audit=STATE/'cleanup_history.json'
 old=[]
 try:old=json.loads(audit.read_text(encoding='utf-8'))[-99:]
 except (OSError,ValueError):pass
 old.append({'timestamp_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'removed':removed})
 audit.write_text(json.dumps(old,indent=2)+'\n',encoding='utf-8')
 return removed
if __name__=='__main__':print('Safe cleanup:',cleanup())
