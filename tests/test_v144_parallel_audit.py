from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'tools/run_source_audit.py').read_text()
assert 'ThreadPoolExecutor' in s and 'as_completed' in s
assert 'max_workers=args.jobs' in s
assert 'subprocess.TimeoutExpired' in s
assert 'results.sort(key=' in s
assert 'source_test_audit.json' in s
assert 'START HERE' in (root/'START_HERE.bat').read_text()
print('PASS: parallel audit contract')
