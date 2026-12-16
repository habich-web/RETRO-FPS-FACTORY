"""Conservative native test cache: only exact executable and CMake configuration matches."""
import hashlib, json, os, pathlib, subprocess, sys, time
ROOT=pathlib.Path(__file__).resolve().parents[1]
STATE=ROOT/'tools'/'cache'/'incremental_test_results.json'
def digest(p):
 h=hashlib.sha256()
 with open(p,'rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def main():
 if len(sys.argv)<2:return 2
 exe=pathlib.Path(sys.argv[1]).resolve()
 if not exe.is_file():print('ERROR missing test executable:',exe);return 2
 cmake=ROOT/'tools'/'cache'/'build_msvc_nmake'/'CMakeCache.txt'
 # No cache reuse without a verified build configuration.
 signature={'exe_sha256':digest(exe),'cmake_sha256':digest(cmake) if cmake.is_file() else None,
            'platform':sys.platform,'python':sys.version.split()[0], 'schema':1}
 key=str(exe).lower()
 try:state=json.loads(STATE.read_text())
 except (OSError,ValueError):state={}
 if os.environ.get('RFF_FORCE_TESTS')!='1' and signature['cmake_sha256'] and state.get(key,{}).get('signature')==signature and state[key].get('exit_code')==0:
  print('CACHED PASS (not executed):',exe.name,flush=True);return 0
 print('EXECUTING:',exe.name,flush=True)
 t=time.perf_counter()
 try:result=subprocess.run([str(exe),*sys.argv[2:]],cwd=str(ROOT),check=False)
 except OSError as exc:print('ERROR:',exc);return 2
 print('TEST RESULT:',exe.name,'exit=',result.returncode,'seconds=',round(time.perf_counter()-t,2),flush=True)
 if result.returncode==0 and signature['cmake_sha256']:
  state[key]={'signature':signature,'exit_code':0,'last_executed_utc':time.time()}
  STATE.parent.mkdir(parents=True,exist_ok=True)
  temp=STATE.with_suffix('.tmp');temp.write_text(json.dumps(state,indent=2));temp.replace(STATE)
 else:
  state.pop(key,None)
  STATE.parent.mkdir(parents=True,exist_ok=True)
  STATE.write_text(json.dumps(state,indent=2))
 return result.returncode
if __name__=='__main__':sys.exit(main())
