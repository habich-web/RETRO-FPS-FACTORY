from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'tools/run_source_audit.py').read_text()
assert "choices=('recent','full')" in s
assert '130 <= version_number(p) <=' in s
assert "'scope':args.scope" in s
assert 'source_test_audit.json' in s
print('PASS: audit scopes')
