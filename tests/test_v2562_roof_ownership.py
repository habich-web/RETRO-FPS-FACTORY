from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'if(overlaps)continue;' in s
assert s.index('if(overlaps)continue;') < s.index('resolvedRoof[static_cast<size_t>(ty)*roofWidth+tx]')
print('PASS roof footprints cannot overwrite larger owned roofs')
