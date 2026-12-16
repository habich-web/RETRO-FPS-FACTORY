from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'tools/quality_gate.py').read_text()
assert "from architecture_capture_evidence import collect" in s
assert "record('multi_seed_architecture_capture'" in s
assert "check_timings['multi_seed_architecture_capture']" in s
assert 'record("architecture_known_visual_defects", "BLOCKED"' in s
assert 'record("approved_visual_reference", "BLOCKED"' in s
print('PASS: multi-seed evidence mandatory; visual approval not silently promoted')
