#!/usr/bin/env python3
"""Read-only, automatic post-agent health summary. Never claims Windows gameplay was tested."""
import datetime as dt
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parent.parent
STATE = ROOT / 'reports' / 'autonomous_development'


def build_report():
    rows = []
    path = STATE / 'events.jsonl'
    if path.exists():
        for line in path.read_text(encoding='utf-8', errors='replace').splitlines():
            try:
                obj = json.loads(line)
                if isinstance(obj, dict) and 'event' in obj:
                    rows.append(obj)
            except (ValueError, TypeError):
                pass
    sessions = [i for i, row in enumerate(rows) if row['event'] == 'session_started']
    current = rows[sessions[-1]:] if sessions else rows
    verified = [r for r in current if r['event'] == 'cycle_verified']
    baseline = next((r for r in current if r['event'] == 'baseline_measured'), None)
    finished = next((r for r in reversed(current) if r['event'] == 'session_finished'), None)
    problems = [r for r in current if r['event'] in ('session_error', 'build_failed_rolled_back',
                 'tests_failed_rolled_back', 'baseline_unreadable', 'blocked_missing_prerequisites',
                 'blocked_codex_authentication', 'no_source_changes')]
    try:
        git = subprocess.run(['git', 'status', '--porcelain'], cwd=ROOT, capture_output=True,
                             text=True, timeout=8, check=False)
        status = f'{len(git.stdout.splitlines())} changed/untracked paths' if git.returncode == 0 else 'NOT VERIFIED'
    except (OSError, subprocess.TimeoutExpired):
        status = 'NOT VERIFIED'
    old = baseline.get('failures', []) if baseline else []
    latest = verified[-1].get('baseline_failures_remaining', old) if verified else old
    lines = [
        'RETRO FPS FACTORY - AUTOMATIC AGENT HEALTH REPORT',
        'Generated: ' + dt.datetime.now().astimezone().isoformat(timespec='seconds'),
        '',
        'Last development session: ' + ('FINISHED' if finished else 'NOT CONFIRMED FINISHED'),
        f'Verified cycles in last session: {len(verified)}',
        'Roadmap tasks remaining: ' + (str(finished.get('tasks_remaining')) if finished else 'NOT VERIFIED'),
        f'Historical regression failures at baseline: {len(old)}',
        f'Historical regression failures after last verified cycle: {len(latest)}',
        f'Build/test rollback or execution issues in last session: {len(problems)}',
        'Git working tree: ' + status,
        'Windows game launch and visual quality: NOT VERIFIED by this report',
        'FPS performance: NOT VERIFIED by this report',
        '',
        'Unresolved regression checks:',
    ]
    lines += [' - ' + str(x) for x in latest] or [' (none reported by latest verification)']
    if problems:
        lines += ['', 'Events requiring review:']
        lines += [' - ' + str(x.get('event')) + ': ' + str(x.get('reason', x.get('error', ''))) for x in problems]
    lines += ['', 'This is a log-derived status, not a substitute for an in-game visual test.']
    return '\n'.join(lines) + '\n'


def main():
    STATE.mkdir(parents=True, exist_ok=True)
    report = build_report()
    (STATE / 'HEALTH_REPORT.txt').write_text(report, encoding='utf-8')
    print(report)
    return 0

if __name__ == '__main__':
    raise SystemExit(main())
