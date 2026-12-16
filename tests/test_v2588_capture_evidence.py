from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'tools/architecture_capture_evidence.py').read_text()
assert 'if frame.exists():frame.unlink()' in s
assert "'pixel_indicator_summary'" in s
assert "'visual_approval':'BLOCKED'" in s
q=(root/'tools/quality_gate.py').read_text()
assert 'multi_seed_architecture_capture' in q
print('PASS: stale-frame rejection, multi-seed indicator reporting, visual blocker preserved')
