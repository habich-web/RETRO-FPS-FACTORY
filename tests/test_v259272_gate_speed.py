"""Ensure conservative source hashing is shared, not recomputed per test."""
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'tools/quality_gate.py'
s=p.read_text(encoding='utf-8')
assert s.count('maintenance.digest(shared_inputs, sys.version)') == 1
assert 'maintenance.previous("test:" + test.name, shared_fingerprint)' in s
assert 'maintenance.store(name, shared_fingerprint, status)' in s
assert 'check_timings["python_cache_fingerprint"]' in s
assert 'check_timings["python_test_suite"]' in s
assert '"tests", "tools", "engine", "generator"' in s
print('PASS: single conservative source fingerprint, preserved cache contracts and timing')
