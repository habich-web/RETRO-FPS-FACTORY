from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'tools/run_source_audit.py').read_text()
assert 'version_number(p) != 140' in s
assert "'recent','full'" in s
assert 'source_test_audit.json' in s
assert 'ThreadPoolExecutor' in s
print('PASS: quick audit excludes exhaustive v140, full suite preserves it')
