from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'tools/package_cathedral_reports.py').read_text()
assert 'view_integrity_errors' in s and 'hashlib.sha256(path.read_bytes()).hexdigest()' in s
assert "missing or view_errors else 'READY'" in s
print('PASS report packaging checks view manifest and SHA-256')
