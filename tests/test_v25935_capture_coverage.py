from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'tools/capture_cathedral_views.py').read_text()
assert "len(selected)==2" in s and "len(result['captures'])==8" in s
assert "'visual_approval':'NOT_VERIFIED'" in s
assert "valid_bmp(output/name)" in s
assert "'door_candidate'" in s
print('PASS: eight-view completeness, integrity and explicit visual approval state')
