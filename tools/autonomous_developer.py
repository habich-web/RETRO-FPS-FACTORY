"""Bounded, local Codex-driven development sessions with rollback and audit logs.
Requires Python 3, Git, Codex CLI and the project's existing Windows build toolchain.
"""
import argparse
import datetime as dt
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
import re
import hashlib
import signal
from autonomous_local_env import configure
from agent_source_map import prompt_hints
from agent_intelligence import plan_tasks, task_category, read_memory, record_verified

ROOT = Path(__file__).resolve().parent.parent
STATE = ROOT / 'reports' / 'autonomous_development'
TASKS = ROOT / 'config' / 'autonomous_tasks.txt'
ROADMAP = ROOT / 'config' / 'autonomous_roadmap.txt'
EXCLUDE = ['logs/', 'reports/', 'build/', 'dist/', 'tools/cache/', '__pycache__/', '*.pyc', '*.exe', '*.obj', '*.pdb', '*.dll']


def record(event, **fields):
    STATE.mkdir(parents=True, exist_ok=True)
    row = {'at': dt.datetime.now().astimezone().isoformat(timespec='seconds'), 'event': event, **fields}
    with (STATE / 'events.jsonl').open('a', encoding='utf-8') as f:
        f.write(json.dumps(row, ensure_ascii=False) + '\n')
    print(f"[{row['at']}] {event}: " + ', '.join(f'{k}={v}' for k, v in fields.items()), flush=True)


def run(args, timeout, logfile=None):
    """Bound a command and terminate its Windows process tree on timeout.

    No process-tree cancellation is perfect against a deliberately detached child.
    """
    start = time.monotonic()
    creationflags = subprocess.CREATE_NEW_PROCESS_GROUP if sys.platform.startswith('win') else 0
    proc = subprocess.Popen(args, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, errors='replace', shell=False, creationflags=creationflags)
    try:
        output, _ = proc.communicate(timeout=max(0.1, float(timeout)))
        code = proc.returncode
    except subprocess.TimeoutExpired:
        if sys.platform.startswith('win'):
            # /T includes children launched by cmd.exe, npm and Codex.
            subprocess.run(['taskkill', '/PID', str(proc.pid), '/T', '/F'],
                           capture_output=True, timeout=15, check=False)
        else:
            proc.kill()
        try:
            output, _ = proc.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            output, _ = proc.communicate()
        output = (output or '') + '\nTIMEOUT: process tree termination requested.\n'
        code = 124
    if logfile:
        Path(logfile).write_text(output or '', encoding='utf-8')
    return code, round(time.monotonic() - start, 2), (output or '')[-2000:]


def load_tasks():
    """Use a finite, reviewed roadmap after the initial task queue is exhausted.

    Never invent tasks or loop over already completed tasks to fill the clock.
    """
    result = []
    seen = set()
    for path in (TASKS, ROADMAP):
        if not path.is_file():
            continue
        for line in path.read_text(encoding='utf-8').splitlines():
            task = line.strip()
            if task and not task.startswith('#') and task_id(task) not in seen:
                result.append(task)
                seen.add(task_id(task))
    return result


def task_id(task):
    return hashlib.sha256(task.encode('utf-8')).hexdigest()[:16]


def completed_tasks(tasks):
    """Reconcile durable completion ledger, previous verified event logs, and Git history.

    A verified cycle alone is insufficient if its commit was not retained.
    Git history is authoritative where available; the ledger is informational.
    """
    completed = set()
    rc, _, history = git('log', '--format=%s', '-n', '500')
    if rc == 0:
        for task in tasks:
            if any(line.startswith('Autonomous verified cycle ') and line.endswith(task[:65])
                   for line in history.splitlines()):
                completed.add(task_id(task))
    return completed


def task_attempts():
    """Persist scheduling attempts, never equate attempted work with verified work."""
    path = STATE / 'task_attempts.json'
    try:
        data = json.loads(path.read_text(encoding='utf-8'))
        return data if isinstance(data, dict) else {}
    except (FileNotFoundError, ValueError, OSError):
        return {}


def save_attempts(attempts):
    STATE.mkdir(parents=True, exist_ok=True)
    path = STATE / 'task_attempts.json'
    temp = path.with_suffix('.tmp')
    temp.write_text(json.dumps(attempts, indent=2, sort_keys=True) + '\n', encoding='utf-8')
    temp.replace(path)


def recent_verified_context(limit=4):
    """Compact durable Git context avoids rediscovering recently completed work."""
    try:
        result = subprocess.run(['git', 'log', '-n', str(limit + 5), '--format=%s'],
                                cwd=ROOT, capture_output=True, text=True, timeout=8, check=True)
        lines = [x.strip() for x in result.stdout.splitlines()
                 if x.startswith(('Autonomous verified cycle ', 'Autonomous incremental checkpoint '))]
        return ('Recently verified work (do not repeat without evidence of a regression):\n' +
                '\n'.join(' - ' + x[:150] for x in lines[:limit]) + '\n') if lines else ''
    except (OSError, subprocess.SubprocessError):
        return ''


def scoped_prompt(task, previous_attempts, short_session):
    """Prioritize a small independently testable improvement in short sessions."""
    if not short_session:
        return task
    return (f'OVERALL TASK: {task}\n'
            'SHORT SESSION: Complete ONE small, useful, self-contained part of this task. '
            'Choose a narrowly scoped source fix or one focused regression test that can be finished '
            'in about 60 seconds. Do not attempt the entire task, broad refactors, or a full build. '
            'Read only the relevant files, edit immediately, and finish promptly. '
            f'This task has had {previous_attempts} previous short attempts. '
            'An unverified attempt does not mean the task is done. '
            'Describe remaining work clearly.\n')


def save_progress(completed, tasks):
    path = STATE / 'task_progress.json'
    payload = {'completed_ids': sorted(completed),
               'completed_count': len(completed), 'task_count': len(tasks),
               'note': 'Reconciled against verified Git commit messages at session start.'}
    tmp = path.with_suffix('.tmp')
    tmp.write_text(json.dumps(payload, indent=2) + '\n', encoding='utf-8')
    tmp.replace(path)


def locate_tool(name):
    """Find freshly installed Windows tools even when this CMD inherited an old PATH."""
    found = shutil.which(name)
    if found:
        return found
    if not sys.platform.startswith('win'):
        return None
    home = Path.home()
    program_files = Path(os.environ.get('ProgramFiles', r'C:\Program Files'))
    appdata = Path(os.environ.get('APPDATA', str(home / 'AppData' / 'Roaming')))
    candidates = {
        'git': [program_files / 'Git' / 'cmd' / 'git.exe', program_files / 'Git' / 'bin' / 'git.exe'],
        'codex': [appdata / 'npm' / 'codex.cmd', program_files / 'nodejs' / 'codex.cmd'],
    }
    return str(next((p for p in candidates.get(name, []) if p.is_file()), '')) or None


def tool_command(name, *args):
    path = locate_tool(name)
    if not path:
        raise RuntimeError(f'{name} not installed or not discoverable')
    # Windows .cmd launchers must be invoked via cmd.exe for reliable execution.
    if sys.platform.startswith('win') and path.lower().endswith(('.cmd', '.bat')):
        return ['cmd', '/d', '/c', path, *args]
    return [path, *args]


def codex_authenticated():
    """Check login state without printing or storing tokens."""
    try:
        rc, _, output = run(tool_command('codex', 'login', 'status'), 30)
    except (OSError, RuntimeError):
        return False
    # CLI login status may use either ChatGPT or API-key credentials.
    # A zero exit code is the supported success signal; never log output.
    return rc == 0


def git(*args, timeout=30):
    return run(tool_command('git', *args), timeout)


def ensure_repo():
    """Own a project-local repository; never touch an unrelated parent repository."""
    if not locate_tool('git'):
        raise RuntimeError('Git not installed. Install Git for Windows first.')
    # A project extracted under another Git checkout must not inherit that
    # checkout's dirty status, commits, or rollback behavior.
    local_git = ROOT / '.git'
    if not local_git.exists():
        code, _, msg = git('init', str(ROOT))
        if code:
            raise RuntimeError('Unable to initialize project-local Git: ' + msg)
        record('project_repository_initialized', path=str(ROOT))
    code, _, top = git('rev-parse', '--show-toplevel')
    if code or Path(top.strip()).resolve() != ROOT.resolve():
        raise RuntimeError('Git repository root is not the game folder; refusing to modify another repository.')
    ignore = ROOT / '.gitignore'
    if not ignore.exists():
        ignore.write_text('\n'.join(EXCLUDE) + '\n', encoding='utf-8')
    # Preserve any user changes already in a local repository: create an
    # explicit, recoverable baseline commit instead of discarding them.
    code, _, status = git('status', '--porcelain', '--untracked-files=normal')
    if code:
        raise RuntimeError('Unable to inspect local project changes: ' + status)
    if status.strip():
        record('baseline_changes_detected', files=len(status.splitlines()))
    code, _, msg = git('add', '-A', timeout=60)
    if code: raise RuntimeError('git add failed: ' + msg)
    code, _, msg = git('diff', '--cached', '--quiet')
    if code == 1:
        code, _, msg = git('-c', 'user.name=Retro FPS Local Agent', '-c', 'user.email=local-agent@localhost',
                           'commit', '-m', 'Safety snapshot before autonomous development', timeout=90)
        if code: raise RuntimeError('Cannot create safety snapshot: ' + msg)
        record('safety_snapshot_created')
    elif code: raise RuntimeError('git diff failed: ' + msg)
    code, _, status = git('status', '--porcelain')
    if code or status.strip():
        raise RuntimeError('Project still contains uncommitted files after safety snapshot: ' + status[-600:])


def checkpoint(message):
    code, _, msg = git('add', '-A', timeout=60)
    if code: raise RuntimeError(msg)
    code, _, _ = git('diff', '--cached', '--quiet')
    if code == 0: return False
    if code != 1: raise RuntimeError('Unable to inspect staged changes')
    code, _, msg = git('-c', 'user.name=Retro FPS Local Agent', '-c', 'user.email=local-agent@localhost',
                       'commit', '-m', message, timeout=90)
    if code: raise RuntimeError(msg)
    return True


def rollback():
    # Restores only tracked project changes and removes only untracked project files.
    # Runtime artifacts are ignored via .gitignore and remain available for diagnostics.
    code, _, msg = git('reset', '--hard', 'HEAD')
    if code: raise RuntimeError('Rollback failed: ' + msg)
    code, _, msg = git('clean', '-fd')
    if code: raise RuntimeError('Untracked cleanup failed: ' + msg)


def failing_checks(output):
    """Extract stable test identifiers; fail closed on unrecognized nonzero output."""
    return set(re.findall(r'^FAIL\s+([^\s]+)', output, flags=re.MULTILINE))


def tracked_change_paths():
    """Count actual Git changes, not the test selector's architecture-file inventory."""
    rc, _, output = git('status', '--porcelain', '--untracked-files=all')
    if rc: raise RuntimeError('Cannot inspect cycle change scope: ' + output)
    return [line[3:] for line in output.splitlines() if len(line) >= 4]


def requires_native_build(changed_paths):
    """Conservative gate: skip C++ compilation ONLY for isolated Python/docs changes.

    Unknown, renamed, deleted, build/config, assets and source paths always compile.
    Full fast regression tests still run for every accepted cycle.
    """
    if not changed_paths:
        return True
    safe_prefixes = ('tests/', 'tools/tests/', 'docs/', 'documentation/')
    safe_exact = {'readme.md', 'changelog.md'}
    for raw in changed_paths:
        name = raw.replace('\\', '/').lower().strip()
        if ' -> ' in name or name.startswith('..'):
            return True
        if name in safe_exact:
            continue
        if name.endswith(('.py', '.md', '.txt')) and name.startswith(safe_prefixes):
            continue
        # Only standalone test runners are safe to change without native build.
        if name.startswith('tools/test_') and name.endswith('.py'):
            continue
        return True
    return False


def preserve_failed_cycle(cycle, reason):
    """Save a binary Git patch and untracked files outside the rollback target.

    The project may have files ignored by Git; only changes reported by Git
    are recoverable. Recovery files live in reports/ (ignored by the project).
    """
    destination = STATE / 'recovery' / f'cycle_{cycle:02d}'
    destination.mkdir(parents=True, exist_ok=True)
    rc, _, _ = git('diff', '--binary', '--output', str(destination / 'tracked.patch'), timeout=90)
    if rc: raise RuntimeError('Unable to preserve tracked diff; refusing rollback')
    rc, _, raw = git('ls-files', '--others', '--exclude-standard', '-z')
    if rc: raise RuntimeError('Unable to list untracked changes; refusing rollback')
    copied = 0
    for name in raw.split('\0'):
        if not name: continue
        rel = Path(name)
        if rel.is_absolute() or '..' in rel.parts: raise RuntimeError('Unsafe untracked path: ' + name)
        source = (ROOT / rel).resolve()
        if not source.is_relative_to(ROOT.resolve()): raise RuntimeError('Untracked path escapes repository')
        if source.is_file():
            target = destination / 'untracked' / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
            copied += 1
    (destination / 'README.txt').write_text(
        f'Cycle {cycle}: {reason}\nTracked edits: tracked.patch (apply only after review).\n'
        f'Untracked files copied: {copied}\nThis is a recovery copy, NOT a verified release.\n', encoding='utf-8')
    record('failed_cycle_preserved', cycle=cycle, location=str(destination), untracked_files=copied)


def restore_after_failure(cycle, reason):
    preserve_failed_cycle(cycle, reason)
    rollback()


def assess_agent_result(exit_code, changed_paths, seconds_remaining, short_session):
    """A timed-out agent may leave valid edits; verify them, never auto-accept them."""
    if exit_code not in (0, 124):
        return 'reject_agent_error'
    if not changed_paths:
        return 'reject_no_changes'
    if len(changed_paths) > 30:
        return 'reject_scope'
    # Build + tests + checkpoint require a real deadline margin.
    if seconds_remaining < (90 if short_session else 120):
        return 'preserve_insufficient_time'
    return 'verify_timeout' if exit_code == 124 else 'verify_normal'


def main():
    # Scope subprocess temp/cache paths before Codex or any build command runs.
    configure(ROOT)
    p = argparse.ArgumentParser()
    p.add_argument('--minutes', type=int, default=60, choices=[5, 30, 60, 90, 120])
    p.add_argument('--max-cycles', type=int, default=12)
    p.add_argument('--priority-order', action='store_true', help='Prioritize fixes and performance while preserving task identity')
    p.add_argument('--allow-unrestricted-codex', action='store_true',
                   help='Explicitly authorized unrestricted Codex execution; WARNING: Codex commands can access files outside this project')
    p.add_argument('--dry-run', action='store_true', help='Check prerequisites without modifying source')
    args = p.parse_args()
    if not sys.platform.startswith('win') and not args.dry_run:
        raise RuntimeError('The autonomous runner is intended for Windows.')
    missing = [name for name in ('git', 'codex') if not locate_tool(name)]
    if missing:
        record('blocked_missing_prerequisites', missing=missing)
        return 2
    if not TASKS.is_file():
        record('blocked_missing_task_file', path=str(TASKS))
        return 2
    if args.dry_run:
        record('prerequisites_ok', tasks=str(TASKS), codex=locate_tool('codex'))
        return 0
    if not codex_authenticated():
        record('blocked_codex_authentication', action='Select option 7 in the autonomous menu to sign in to Codex')
        return 3
    if not args.allow_unrestricted_codex:
        record('blocked_windows_sandbox', reason='Codex v0.165.0 reported read-only and PowerShell blocked by policy despite workspace-write request',
               action='Use menu option 8 only if you explicitly accept unrestricted Codex process permissions')
        return 4
    record('local_work_directories', path=str(ROOT / 'tools' / 'cache' / 'autonomous'), guarantee='best_effort_not_sandbox')
    record('unrestricted_codex_authorized', warning='Codex has OS user permissions; Git rollback does not protect files outside project')
    ensure_repo()
    tasks = load_tasks()
    if not tasks: raise RuntimeError('No development tasks configured.')
    deadline = time.monotonic() + args.minutes * 60
    completed = completed_tasks(tasks)
    save_progress(completed, tasks)
    record('task_progress_loaded', completed=len(completed), remaining=len(tasks)-len(completed))
    record('session_started', minutes=args.minutes, max_cycles=args.max_cycles, git=locate_tool('git'), codex=locate_tool('codex'))
    # Measure the existing test baseline before changing any code. A failure
    # present in the baseline is not automatically attributed to Codex.
    baseline_rc, _, baseline_output = run(['cmd', '/d', '/c', 'tools\\commands\\FAST_DEV.bat'],
                                         min(600, max(5, deadline - time.monotonic() - (35 if args.minutes == 5 else 120))),
                                         STATE / 'baseline_fast_dev.log')
    baseline_failures = failing_checks((STATE / 'baseline_fast_dev.log').read_text(encoding='utf-8'))
    if baseline_rc and not baseline_failures:
        record('baseline_unreadable', exit_code=baseline_rc, action='Inspect baseline_fast_dev.log')
        return 2
    record('baseline_measured', exit_code=baseline_rc, failures=sorted(baseline_failures))
    successes = 0
    attempts = task_attempts()
    pending = [(index, task) for index, task in enumerate(tasks) if task_id(task) not in completed]
    pending = plan_tasks(pending, reorder=args.priority_order)
    record('roadmap_queue_loaded', total=len(tasks), queued=len(pending), roadmap_file=str(ROADMAP), priority_order=args.priority_order)
    for attempt, (index, task) in enumerate(pending[:args.max_cycles], start=1):
        if (STATE / 'STOP').exists():
            record('user_stop_requested')
            break
        remaining = deadline - time.monotonic()
        # Reserve sufficient time for compilation, regression checks and Git commit.
        reserve = 115 if args.minutes == 5 else 180
        if remaining < (reserve + (45 if args.minutes == 5 else 90)):
            record('time_budget_exhausted', seconds_remaining=int(remaining))
            break
        record('cycle_started', cycle=attempt, task_index=index+1, task=task, seconds_remaining=int(remaining))
        tid = task_id(task)
        prior_attempts = int(attempts.get(tid, 0))
        prompt = (
            'You are developing RETRO FPS FACTORY, a Windows C++20/SDL3/OpenGL FPS engine. '
            'Implement this task in the existing source, not just a plan: ' + scoped_prompt(task, prior_attempts, args.minutes == 5) + '\n'
            + prompt_hints(task) + recent_verified_context() + read_memory(STATE) +
            'Quality target: improve the reusable procedural game generator, not only a single hardcoded RIFT ASSAULT map. '
            'Prioritize visible, structurally connected Gothic geometry, stable door clearance, original enemies, modern controls, and measured FPS. '
            'Implement cohesive changes where practical; never trade away collision, renderer state correctness or reproducibility for appearance. '
            'A text-only test cannot establish screenshot quality or Windows runtime FPS. ' +
            'Preserve the five-file root layout, prior gameplay, Gothic architecture, and diagnostics. '
            'Do not install software, disable antivirus, delete user files, access secrets, '
            'run network downloads, or modify files outside this repository. '
            'Use the supplied source-navigation hints first to avoid repeated broad scans. '
            'Group related implementation edits within this cycle, but keep a reviewable scope. '
            'Reuse existing build caches; do not clean/reconfigure without a demonstrated need. '
            'Keep changes focused, inspect relevant source, add meaningful regression checks, '
            'and do not run the Windows GUI or FPS capture. '
            'You MUST make at least one meaningful, safe source or regression-test change. '
            'If blocked, explain the exact reason in the final response instead of claiming completion. '
            'Finish by describing exact changed files and tests. '
        )
        log = STATE / f'cycle_{attempt:02d}_agent.log'
        # Noninteractive Codex exec with explicit workspace-write sandbox.
        # Do not pass --full-auto: the installed CLI rejected it after exec.
        timeout = min(1800, 105 if args.minutes == 5 else 900, max(1, int(remaining - reserve)))
        record('agent_time_budget', cycle=attempt, seconds=timeout, verification_reserve=reserve)
        attempts[tid] = prior_attempts + 1
        save_attempts(attempts)
        rc, elapsed, tail = run(tool_command('codex', 'exec', '--sandbox', 'danger-full-access', '--skip-git-repo-check', prompt), timeout, log)
        if rc:
            record('agent_failed', cycle=attempt, exit_code=rc, seconds=elapsed, tail=tail[-400:])
        paths = tracked_change_paths()
        remaining = deadline - time.monotonic()
        decision = assess_agent_result(rc, paths, remaining, args.minutes == 5)
        record('agent_result_assessed', cycle=attempt, decision=decision,
               changed_files=len(paths), seconds_remaining=int(remaining))
        if decision == 'reject_no_changes':
            record('no_source_changes', cycle=attempt, seconds=elapsed,
                   agent_log=str(log), transcript_tail=tail[-900:])
            break
        if decision not in ('verify_timeout', 'verify_normal'):
            restore_after_failure(attempt, decision)
            break
        if decision == 'verify_timeout':
            record('timeout_changes_entering_verification', cycle=attempt,
                   note='No trust in agent self-tests; Windows build and baseline-aware regression gate required')
        # Actual Windows compilation, then fast regression checks. Both must pass.
        if requires_native_build(paths):
            build_rc, build_secs, _ = run(['cmd', '/d', '/c', 'tools\\build_msvc_cmd.bat'],
                                          min(900, max(1, remaining - (15 if args.minutes == 5 else 35))), STATE / f'cycle_{attempt:02d}_build.log')
        else:
            build_rc, build_secs = 0, 0.0
            record('native_build_skipped_safe_python_docs_only', cycle=attempt,
                   changed_paths=paths, note='Full fast regression gate still required')
        if build_rc:
            record('build_failed_rolled_back', cycle=attempt, exit_code=build_rc, seconds=build_secs)
            restore_after_failure(attempt, "build failed")
            break
        remaining = deadline - time.monotonic()
        test_rc, test_secs, test_output = run(['cmd', '/d', '/c', 'tools\\commands\\FAST_DEV.bat'],
                                   min(600, max(1, remaining - (5 if args.minutes == 5 else 15))), STATE / f'cycle_{attempt:02d}_tests.log')
        test_failures = failing_checks((STATE / f'cycle_{attempt:02d}_tests.log').read_text(encoding='utf-8'))
        new_failures = test_failures - baseline_failures
        if test_rc and (new_failures or not test_failures):
            record('tests_failed_rolled_back', cycle=attempt, exit_code=test_rc,
                   seconds=test_secs, new_failures=sorted(new_failures))
            restore_after_failure(attempt, 'new test failures or unreadable test results')
            break
        if test_rc:
            record('baseline_failures_unchanged', cycle=attempt,
                   existing_failures=sorted(test_failures & baseline_failures))
        checkpoint((f'Autonomous incremental checkpoint {index+1}: ' if args.minutes == 5 else f'Autonomous verified cycle {index+1}: ') + task[:65])
        if args.minutes != 5:
            completed.add(task_id(task))
        else:
            record('incremental_checkpoint', cycle=attempt, task_index=index+1, note='Verified partial change; task remains open for subsequent sessions')
        save_progress(completed, tasks)
        record_verified(STATE, task, paths, build_secs, test_secs)
        successes += 1
        record('cycle_verified', cycle=attempt, salvaged_after_timeout=(rc == 124), build_seconds=build_secs, test_seconds=test_secs, baseline_failures_remaining=sorted(test_failures & baseline_failures))
    if len(completed) == len(tasks):
        record('roadmap_exhausted', action='Add reviewed tasks to config/autonomous_roadmap.txt; no arbitrary tasks generated')
    record('session_finished', verified_cycles=successes, tasks_remaining=len(tasks)-len(completed), source='current working tree',
           next_step='Run CAPTURE_AND_SEND.bat for cathedral screenshots and FPS')
    (STATE / 'SUMMARY.txt').write_text(
        f'Autonomous development completed. Verified cycles: {successes}\n'
        'Review events.jsonl and cycle logs. Run CAPTURE_AND_SEND.bat to produce Windows screenshots and FPS evidence.\n',
        encoding='utf-8')
    return 0 if successes else 1


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (RuntimeError, OSError) as e:
        record('session_error', error=str(e))
        sys.exit(2)
