#!/usr/bin/env python3
"""Fast, non-release development checks. Never grants visual/release approval."""
from pathlib import Path
import argparse, json, subprocess, sys, time, hashlib
ROOT = Path(__file__).resolve().parents[1]
REPORT = ROOT / 'reports' / 'fast_dev_latest.json'
CORE = ['test_v25942_renderer_scope.py', 'test_v25941_visual_geometry.py', 'test_v25940_visual_geometry.py', 'test_v25939_visual_geometry.py']
ARCHITECTURE = ['test_v259228_roof_visibility.py', 'test_v259227_pointed_roof.py', 'test_v259226_executable_identity.py', 'test_v259219_overlap_ownership.py', 'test_v259217_cathedral_renaissance.py', 'test_v259216_major_cathedral.py', 'test_v259215_architecture_materials.py', 'test_v259212_coffers_materials.py', 'test_v259208_vault_composition.py', 'test_v259206_visible_vaults.py']
CAPTURE = ['test_v25932_multiview.py', 'test_v25931_slab_audit.py', 'test_v25927_doorway_geometry.py']
PACKAGING = ['test_release_package_integrity.py', 'test_release_entrypoints.py', 'test_v25925_report_package.py']

def select(group):
    return list(dict.fromkeys({'renderer':CORE+CAPTURE+ARCHITECTURE, 'architecture':CORE+CAPTURE+ARCHITECTURE, 'capture':CAPTURE+PACKAGING,
        'packaging':PACKAGING, 'all':CORE+CAPTURE+ARCHITECTURE+PACKAGING}[group]))

def changed_groups(root=ROOT):
    """Conservative file fingerprints; unknown changes trigger all focused checks."""
    paths = [p for base in ('engine', 'generator', 'tools', 'tests')
             for p in (root/base).rglob('*') if p.is_file() and p.suffix in ('.cpp','.hpp','.h','.py','.bat')]
    current={str(p.relative_to(root)).replace('\\','/'):hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
    snapshot=root/'reports'/'fast_dev_fingerprints.json'
    try: previous=json.loads(snapshot.read_text(encoding='utf-8'))
    except (OSError,ValueError): previous={}
    changed={p for p in set(current)|set(previous) if current.get(p)!=previous.get(p)}
    if not previous or any(p.startswith('engine/') or p.startswith('generator/') for p in changed): group='architecture'
    elif any('capture' in p or 'cathedral' in p for p in changed): group='capture'
    elif changed and all(p.startswith('tests/') or p.startswith('tools/') for p in changed): group='all'
    else: group='all'
    return group,current,changed

def run(group, root=ROOT):
    started=time.perf_counter()
    entries=[]
    for name in select(group):
        path=root/'tests'/name
        if not path.is_file():
            entries.append({'test':name,'status':'FAIL','detail':'Missing test file'})
            print('FAIL',name,'(missing)',flush=True)
            continue
        try:
            p=subprocess.run([sys.executable,str(path)],cwd=root,capture_output=True,text=True,timeout=60)
            status='PASS' if p.returncode==0 else 'FAIL'
            detail=(p.stdout+'\n'+p.stderr)[-1500:]
        except (OSError,subprocess.TimeoutExpired) as exc:
            status='FAIL';detail=str(exc)
        entries.append({'test':name,'status':status,'detail':detail})
        print(status,name,flush=True)
    report={'version':(root/'VERSION').read_text().strip() if (root/'VERSION').exists() else 'unknown',
            'mode':'FAST_DEVELOPMENT_ONLY','group':group,'elapsed_seconds':round(time.perf_counter()-started,3),
            'checks':entries,'failed':sum(e['status']=='FAIL' for e in entries),
            'release_approved':False,'windows_compilation_verified':False,'visual_approval':'NOT_VERIFIED',
            'note':'Fast checks never replace native compilation, full quality gate, or visual review.'}
    (root/'reports').mkdir(exist_ok=True)
    (root/'reports'/'fast_dev_latest.json').write_text(json.dumps(report,indent=2)+'\n')
    print('FAST DEVELOPMENT:',len(entries)-report['failed'],'PASS,',report['failed'],'FAIL; full release gate still required')
    return 1 if report['failed'] else 0

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--group',choices=['renderer','architecture','capture','packaging','all','auto'],default='renderer')
    args=p.parse_args()
    if args.group!='auto':return run(args.group)
    group,current,changed=changed_groups()
    print('AUTO CHECKS:',group,'changed files:',len(changed),flush=True)
    result=run(group)
    if result==0:
        (ROOT/'reports'/'fast_dev_fingerprints.json').write_text(json.dumps(current,indent=2)+'\n',encoding='utf-8')
    return result
if __name__=='__main__':sys.exit(main())
