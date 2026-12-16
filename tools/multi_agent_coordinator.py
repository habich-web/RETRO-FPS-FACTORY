"""Opt-in four-worker Codex coordinator. Isolated Git worktrees; serial verified integration.

Security: Codex has Windows user permissions, not an OS sandbox. Worktrees isolate
Git edits, not arbitrary filesystem writes. Requires explicit operator consent.
"""
import concurrent.futures
import datetime as dt
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import zipfile
import uuid
import tempfile

ROOT = Path(__file__).resolve().parent.parent
STATE = ROOT / 'reports' / 'autonomous_development'
STOP = STATE / 'STOP'
WORK = ROOT / 'tools' / 'cache' / 'multi_agent'
TASKS = ROOT / 'config' / 'autonomous_roadmap.txt'
from autonomous_developer import load_tasks, completed_tasks, task_id
REFS = ROOT / 'references' / 'agent_targets'
ROLE_NAMES = ('architecture', 'performance', 'gameplay', 'quality')
LOCAL_TMP = ROOT / 'tools' / 'cache' / 'agent31_tmp'
LOCAL_HOME = ROOT / 'tools' / 'cache' / 'agent31_home'


def local_environment():
    """Direct temporary/build files into project. Not an OS confinement boundary."""
    for folder in (LOCAL_TMP, LOCAL_HOME, WORK, STATE):
        folder.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.update({'TMP':str(LOCAL_TMP), 'TEMP':str(LOCAL_TMP), 'TMPDIR':str(LOCAL_TMP),
                'CMAKE_TEMP_DIR':str(LOCAL_TMP), 'CMAKE_BUILD_PARALLEL_LEVEL':'2',
                'RETRO_FPS_AGENT_WORKSPACE':str(ROOT),
                'XDG_CACHE_HOME':str(ROOT/'tools'/'cache'/'xdg'),
                'PIP_CACHE_DIR':str(ROOT/'tools'/'cache'/'pip')})
    return env


def require_isolation():
    """Fail closed unless running from the mapped Windows Sandbox project.

    This is a defense-in-depth check, not a cryptographic sandbox attestation.
    The actual host boundary is supplied by Windows Sandbox .wsb mapping.
    """
    expected = Path(r'C:\Users\WDAGUtilityAccount\Desktop\RETRO_FPS_FACTORY')
    if (os.name != 'nt' or os.environ.get('USERNAME', '').lower() != 'wdagutilityaccount'
            or os.environ.get('RETRO_FPS_WINDOWS_SANDBOX') != '1'
            or ROOT.resolve() != expected.resolve()):
        raise RuntimeError('BLOCKED: Agent 3.2 must run through START_FOUR_AGENTS.bat inside Windows Sandbox. No unrestricted fallback.')
    log('workspace_isolation', mode='Windows Sandbox mapped-project', root=str(ROOT),
        warning='Sandbox host mapping is writable; sandbox networking is enabled')


def cmd(argv, cwd=ROOT, timeout=900, capture=True, input_text=None):
    kwargs = {'cwd':str(cwd),'timeout':timeout,'text':True,'encoding':'utf-8','errors':'replace', 'env':local_environment()}
    if capture:kwargs.update(stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if input_text is not None: kwargs['input'] = input_text
    args = [str(x) for x in argv]
    # Windows npm installs Codex as codex.cmd, which CreateProcess cannot
    # reliably launch as a bare `codex` executable with shell=False.
    # Resolve the real executable and invoke .cmd/.bat through cmd.exe.
    if os.name == 'nt':
        executable = shutil.which(args[0])
        if executable is None:
            raise FileNotFoundError(f'Executable not found on PATH: {args[0]}')
        args[0] = executable
        if Path(executable).suffix.lower() in ('.cmd', '.bat'):
            comspec = os.environ.get('ComSpec') or shutil.which('cmd.exe')
            if not comspec:
                raise FileNotFoundError('Windows command interpreter cmd.exe not found')
            # Windows subprocess.list2cmdline preserves quoted paths and prompts.
            args = [comspec, '/d', '/s', '/c', subprocess.list2cmdline(args)]
    return subprocess.run(args, **kwargs)

def log(event, **details):
    STATE.mkdir(parents=True, exist_ok=True)
    obj={'time':dt.datetime.now().astimezone().isoformat(), 'event':event, **details}
    with (STATE/'multi_agent_events.jsonl').open('a',encoding='utf8') as f:f.write(json.dumps(obj)+'\n')
    print(event, details,flush=True)

def git(*args, cwd=ROOT, timeout=60):
    result=cmd(['git',*args],cwd,timeout)
    if result.returncode:raise RuntimeError('git '+ ' '.join(args)+': '+result.stdout[-1500:])
    return result.stdout.strip()

def ensure_agent_git_identity():
    """Set an automation identity in this repository only; never edit global config."""
    git('config', '--local', 'user.name', 'RETRO FPS FACTORY Agent')
    git('config', '--local', 'user.email', 'retro-fps-factory-agent@localhost.invalid')
    # Worktrees share the repository config unless worktreeConfig is enabled.
    # Check the actual effective identity before spending Codex quota.
    name = git('var', 'GIT_AUTHOR_IDENT')
    if 'RETRO FPS FACTORY Agent' not in name:
        raise RuntimeError('Agent Git author identity could not be verified')
    log('git_agent_identity_ready', scope='repository-local')

def roadmap():
    return load_tasks()

def load_state():
    p=STATE/'multi_agent_progress.json'
    try:return json.loads(p.read_text(encoding='utf8'))
    except (OSError,ValueError):return {'done':[], 'blocked':{}, 'waves':0}

def save_state(state):
    p=STATE/'multi_agent_progress.json';p.parent.mkdir(parents=True,exist_ok=True)
    tmp=p.with_suffix('.tmp');tmp.write_text(json.dumps(state,indent=2),encoding='utf8');tmp.replace(p)

def references():
    return '\n'.join(f'- {p.name}: {p.relative_to(ROOT)}' for p in sorted(REFS.glob('*.png')))

def role_prompt(role, task):
    return f'''You are the {role.upper()} worker in a four-worker RETRO FPS FACTORY team.\nTASK: {task}\nVisual targets (aspirational reference art, NOT evidence of implemented gameplay):\n{references()}\nReference - Graphics: Gothic sci-fi architecture, dramatic orange/blue lighting, pixel-textured materials.\nReference - Weapons: 18 weapon concepts, matching ammo.\nReference - Enemies: 43 original enemy concepts; no borrowed franchise names.\nReference - HUD: centered portrait, selected weapon/ammo only, middle mouse wheel, RMB alt-fire, keys/secrets left of portrait.\nReference - Power-Ups: compatible pickups, ammo and upgrades.\nImplement real source changes, tests where possible, and preserve working controls. Never weaken tests to pass.\nKeep all generated project files, test executables and temporary artifacts within this worktree or the configured project-local cache. Never create probe.exe outside the project. Do not touch unrelated files or project Git state.\nDo not modify the main working tree, reference images, agent orchestration or saved progress.\nDo not claim screenshots or FPS improvements without actual measurements.\nReturn a concise change summary.\n'''

def worker(role, task, worktree):
    prompt=role_prompt(role,task)
    try:
        r=cmd(['codex','exec','--sandbox','workspace-write','--skip-git-repo-check','-'],worktree,timeout=780,input_text=prompt)
        (STATE/f'{role}_last.log').write_text(r.stdout[-40000:],encoding='utf8')
        if r.returncode:return {'role':role,'ok':False,'reason':f'codex exit {r.returncode}', 'tail':r.stdout[-350:]}
        changes=git('status','--porcelain',cwd=worktree)
        if not changes:return {'role':role,'ok':False,'reason':'no source changes'}
        git('add','-A',cwd=worktree)
        git('commit','-m',f'agent3 {role}: {task[:90]}',cwd=worktree,timeout=90)
        return {'role':role,'ok':True,'sha':git('rev-parse','HEAD',cwd=worktree),'task':task}
    except (subprocess.TimeoutExpired,Exception) as exc:
        return {'role':role,'ok':False,'reason':str(exc)[:300]}

def verify(worktree):
    # Run the project's existing fast regression suite without assuming Windows build availability.
    suite=worktree/'tools'/'fast_dev.py'
    if not suite.exists():
        return False,'BLOCKED: fast_dev_tests.py missing'
    r=cmd([sys.executable,str(suite),'--group','all'],worktree,timeout=300)
    return r.returncode==0, r.stdout[-1500:]

def preserve_dirty_worktree():
    """Back up and stash local edits; never discard them to make workers run."""
    status = git('status', '--porcelain', '-uall')
    if not status:
        return None
    STATE.mkdir(parents=True, exist_ok=True)
    exclude = Path(git('rev-parse', '--absolute-git-dir')) / 'info' / 'exclude'
    exclude.parent.mkdir(parents=True, exist_ok=True)
    existing = exclude.read_text(encoding='utf8') if exclude.exists() else ''
    if '/reports/autonomous_development/' not in existing:
        with exclude.open('a', encoding='utf8') as f: f.write('\n/reports/autonomous_development/\n')
    backup_dir = Path(git('rev-parse', '--absolute-git-dir')) / 'agent_safety_backups'
    backup_dir.mkdir(parents=True, exist_ok=True)
    token = dt.datetime.now().strftime('%Y%m%d_%H%M%S') + '_' + uuid.uuid4().hex[:8]
    archive = backup_dir / ('pre_four_agent_' + token + '.zip')
    # Save complete worktree content of changed paths, plus a patch of tracked edits.
    paths = git('ls-files', '--modified', '--others', '--exclude-standard').splitlines()
    with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr('GIT_STATUS.txt', status + '\n')
        for relative in paths:
            path = ROOT / relative
            if path.is_file() and not path.is_symlink():
                z.write(path, 'files/' + relative.replace('\\', '/'))
        z.writestr('TRACKED_DIFF.patch', git('diff', 'HEAD', '--binary'))
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:
            raise RuntimeError('Safety archive integrity failed; no changes stashed')
    before = git('stash', 'list', '--format=%H').splitlines()
    git('stash', 'push', '--include-untracked', '-m', 'agent3-auto-preserve-' + token, timeout=180)
    after = git('stash', 'list', '--format=%H').splitlines()
    if not after or after[0] in before or git('status', '--porcelain'):
        raise RuntimeError('Unable to establish a clean baseline; safety archive: ' + str(archive))
    log('local_changes_preserved', archive=str(archive), stash=after[0], paths=len(paths))
    return {'archive': str(archive), 'stash': after[0]}


def restore_dirty_worktree(preservation):
    if not preservation:
        return
    stash_sha = preservation['stash']
    try:
        # --index restores the user's original staged/unstaged distinction.
        r = cmd(['git', 'stash', 'apply', '--index', stash_sha], timeout=180)
        if r.returncode:
            log('restore_needs_attention', stash=stash_sha,
                archive=preservation['archive'], details=r.stdout[-1200:])
            return
        # Only drop the saved stash after successful restoration.
        entries = git('stash', 'list', '--format=%gd:%H').splitlines()
        for entry in entries:
            ref, _, sha = entry.partition(':')
            if sha == stash_sha:
                git('stash', 'drop', ref)
                break
        log('local_changes_restored', archive=preservation['archive'])
    except Exception as exc:
        log('restore_needs_attention', stash=stash_sha,
            archive=preservation['archive'], details=str(exc)[:1200])

def main():
    if cmd(['git','--version']).returncode or shutil.which('codex') is None:
        print('BLOCKED: Git and Codex CLI are required.');return 2
    require_isolation()
    ensure_agent_git_identity()
    preservation = preserve_dirty_worktree()
    try:
        return run_clean_coordinator()
    finally:
        restore_dirty_worktree(preservation)

def run_clean_coordinator():
    STATE.mkdir(parents=True,exist_ok=True)
    if STOP.exists():STOP.unlink()
    WORK.mkdir(parents=True,exist_ok=True)
    state=load_state()
    legacy_done=completed_tasks(roadmap())
    for task in roadmap():
        if task_id(task) in legacy_done and task not in state['done']:
            state['done'].append(task)
    save_state(state)
    log('four_agent_start', done=len(state['done']), workers=4)
    while not STOP.exists():
        pending=[t for t in roadmap() if t not in state['done'] and state['blocked'].get(t,0)<2]
        if not pending:
            log('roadmap_exhausted_or_blocked', remaining=len([t for t in roadmap() if t not in state['done']]))
            break
        baseline=git('rev-parse','HEAD')
        assigned=list(zip(ROLE_NAMES[:3],pending[:3]))
        # Fourth agent acts as a separate quality reviewer after implementation.
        worktrees={}
        try:
            for role,task in assigned:
                path=WORK/role
                if path.exists():
                    git('worktree','remove','--force',str(path))
                git('worktree','add','--detach',str(path),baseline)
                worktrees[role]=path
            with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
                futures=[pool.submit(worker,role,task,worktrees[role]) for role,task in assigned]
                results=[f.result() for f in futures]
            # A launcher failure affects every worker; retrying the same missing
            # executable repeatedly cannot make progress and burns time/quota.
            if results and all(not r.get('ok') and ('WinError 2' in r.get('reason','') or 'Executable not found' in r.get('reason','') or 'cmd.exe not found' in r.get('reason','')) for r in results):
                for r in results: log('worker_failed', **r)
                log('launch_blocked', reason='All workers failed to start; check Codex command resolution')
                return 2
            if results and all(not r.get('ok') for r in results):
                reasons = [r.get('reason', '') + ' ' + r.get('tail', '') for r in results]
                if all(any(token in reason for token in (
                    'Author identity unknown', 'unable to auto-detect email address',
                    'codex exit 2', 'unexpected argument', 'WinError 2',
                    'Executable not found', 'cmd.exe not found')) for reason in reasons):
                    for result in results: log('worker_failed', **result)
                    log('shared_startup_blocked', reason='All workers hit the same configuration or CLI failure; no retries')
                    return 2
            for result in results:
                if STOP.exists():break
                task=result.get('task') or dict(assigned)[result['role']]
                if not result['ok']:
                    log('worker_failed',**result)
                    state['blocked'][task]=state['blocked'].get(task,0)+1;save_state(state);continue
                # Review in an isolated worktree, never allow quality agent to change source.
                qa=WORK/'quality'
                if qa.exists():git('worktree','remove','--force',str(qa))
                git('worktree','add','--detach',str(qa),result['sha'])
                diff=git('show','--stat',result['sha'],cwd=worktrees[result['role']])
                review_prompt=f'Review the actual HEAD commit diff against its parent in this worktree for task: {task}. Git commit {result["sha"]}. Change summary: {diff}. Identify risks; do NOT edit any files. Respond with PASS or FAIL and explanation.'
                review=cmd(['codex','exec','--sandbox','workspace-write','--skip-git-repo-check','-'],qa,timeout=420,input_text=review_prompt)
                (STATE/'quality_last.log').write_text(review.stdout[-40000:],encoding='utf8')
                if review.returncode or git('status','--porcelain',cwd=qa) or not re.search(r'(?im)^\s*PASS\b',review.stdout) or re.search(r'(?im)^\s*FAIL\b',review.stdout):
                    log('quality_blocked',role=result['role'],task=task)
                    state['blocked'][task]=state['blocked'].get(task,0)+1;save_state(state);continue
                # Integration in a temporary worktree, then fast-forward main ONLY after tests.
                integration=WORK/'integration'
                if integration.exists():git('worktree','remove','--force',str(integration))
                git('worktree','add','--detach',str(integration),git('rev-parse','HEAD'))
                try:
                    git('cherry-pick',result['sha'],cwd=integration,timeout=90)
                    passed,details=verify(integration)
                    if not passed:
                        log('verification_failed',role=result['role'],task=task,details=details)
                        state['blocked'][task]=state['blocked'].get(task,0)+1;save_state(state);continue
                    # Check original main has not moved and remains clean.
                    old=git('rev-parse','HEAD')
                    if git('status','--porcelain'):
                        log('integration_blocked_main_dirty');return 3
                    new=git('rev-parse','HEAD',cwd=integration)
                    git('merge','--ff-only',new)
                    state['done'].append(task);state['blocked'].pop(task,None);save_state(state)
                    log('verified_integrated',role=result['role'],task=task,old=old,new=new)
                except Exception as exc:
                    log('integration_error',task=task,error=str(exc)[:400]);state['blocked'][task]=state['blocked'].get(task,0)+1;save_state(state)
                finally:
                    git('worktree','remove','--force',str(integration))
        finally:
            for role,path in worktrees.items():
                try:git('worktree','remove','--force',str(path))
                except Exception as exc:log('cleanup_warning',role=role,error=str(exc))
            qa=WORK/'quality'
            if qa.exists():
                try:git('worktree','remove','--force',str(qa))
                except Exception as exc:log('cleanup_warning',role='quality',error=str(exc))
        state['waves']+=1;save_state(state)
        log('wave_complete',waves=state['waves'],verified_total=len(state['done']))
    log('four_agent_stopped',verified_total=len(state['done']))
    return 0

if __name__=='__main__':
    try:sys.exit(main())
    except KeyboardInterrupt:
        log('interrupted');sys.exit(130)
