"""Bounded parallel historical audit; preserves failures and individual diagnostics."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor, as_completed
import argparse, datetime, json, subprocess, sys, time

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--timeout', type=float, default=8, help='Per-test timeout in seconds')
parser.add_argument('--jobs', type=int, default=4, help='Concurrent test processes (1-8)')
parser.add_argument('--scope', choices=('recent','full'), default='recent', help='recent: v1.30+ checks; full: all historical tests including native builds')
args = parser.parse_args()
if args.timeout <= 0 or not 1 <= args.jobs <= 8:
    parser.error('timeout must be positive and jobs must be between 1 and 8')
all_paths = sorted((root / 'tests').glob('test_v*.py'))
def version_number(p):
    import re
    m = re.match(r'test_v(\d+)', p.name)
    return int(m.group(1)) if m else 0
paths = [p for p in all_paths if 130 <= version_number(p) <= 177 and version_number(p) != 140] if args.scope == 'recent' else all_paths

def check(p):
    started = time.monotonic()
    try:
        result = subprocess.run([sys.executable, str(p)], cwd=root, capture_output=True, text=True, timeout=args.timeout)
        status = 'PASS' if result.returncode == 0 else 'FAIL'
        detail = (result.stdout + result.stderr)[-4000:]
    except subprocess.TimeoutExpired as exc:
        status = 'TIMEOUT'
        detail = f'Exceeded {args.timeout}s; requires investigation'
    except OSError as exc:
        status = 'ERROR'
        detail = str(exc)
    return {'test': str(p.relative_to(root)), 'status': status, 'seconds': round(time.monotonic()-started, 3), 'detail': detail}

results = []
with ThreadPoolExecutor(max_workers=args.jobs) as pool:
    futures = {pool.submit(check, p): p for p in paths}
    for future in as_completed(futures):
        results.append(future.result())
results.sort(key=lambda x: x['test'])
counts = {k: sum(x['status'] == k for x in results) for k in ('PASS', 'FAIL', 'TIMEOUT', 'ERROR')}
report = root / 'reports/v1_77_source_test_audit.json'
report.write_text(json.dumps({'version':'1.77.0', 'scope':args.scope, 'selected':len(paths), 'available':len(all_paths), 'run_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(), 'jobs':args.jobs, 'timeout_seconds':args.timeout, 'counts':counts, 'results':results}, indent=2)+'\n')
print(f'Source audit ({args.scope}, {len(paths)}/{len(all_paths)} tests): {counts}; report: {report.relative_to(root)}', flush=True)
for x in results:
    if x['status'] != 'PASS': print(x['status'], x['test'], flush=True)
sys.exit(0 if counts['FAIL']==counts['TIMEOUT']==counts['ERROR']==0 else 1)
