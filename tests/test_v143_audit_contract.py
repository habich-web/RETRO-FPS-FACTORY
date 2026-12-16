from pathlib import Path
root=Path(__file__).resolve().parents[1]
audit=(root/'tools/run_source_audit.py').read_text()
assert 'subprocess.TimeoutExpired' in audit
assert 'source_test_audit.json' in audit
assert 'TIMEOUT' in audit
assert 'START HERE' in (root/'START_HERE.bat').read_text()
print('PASS: v1.43 audit contract')
