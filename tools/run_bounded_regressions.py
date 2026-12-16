#!/usr/bin/env python3
"""Run independent test modules with timeouts and machine-readable results.

This does NOT hide failures or imply that outdated historical tests passed.
Use --all to inventory every historical Python test file.
"""
import argparse
import json
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FOCUSED = ['test_v0980_collision.py', 'test_v0981_shared_architecture.py',
           'test_v0984_unified.py', 'test_v0985_reliability.py',
           'test_v0986_buildings.py', 'test_v0987_stabilization.py']


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--all', action='store_true', help='include every historical Python test module')
    ap.add_argument('--timeout', type=int, default=45, help='timeout per test module in seconds')
    ap.add_argument('--out', type=Path, default=ROOT / 'reports' / 'bounded_regressions.json')
    args = ap.parse_args()
    files = sorted((ROOT / 'tests').glob('test_*.py')) if args.all else [ROOT / 'tests' / f for f in FOCUSED]
    results = []
    for path in files:
        start = time.monotonic()
        try:
            proc = subprocess.run([sys.executable, '-m', 'pytest', '-q', '--tb=short', str(path)],
                                  cwd=ROOT, capture_output=True, text=True, timeout=args.timeout)
            status = 'passed' if proc.returncode == 0 else 'failed'
            output = (proc.stdout + '\n' + proc.stderr)[-6000:]
        except subprocess.TimeoutExpired as exc:
            status = 'timeout'
            output = f'Timed out after {args.timeout}s: {path.name}'
        results.append({'file': path.name, 'status': status,
                        'seconds': round(time.monotonic() - start, 3), 'output': output})
        print(f'{status.upper():7s} {path.name} ({results[-1]["seconds"]}s)', flush=True)
    summary = {key: sum(r['status'] == key for r in results)
               for key in ('passed', 'failed', 'timeout')}
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps({'version': '0.9.87', 'mode': 'all' if args.all else 'focused',
                                    'summary': summary, 'results': results}, indent=2) + '\n')
    print('Summary:', summary, 'report:', args.out)
    return 0 if summary['failed'] == summary['timeout'] == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
