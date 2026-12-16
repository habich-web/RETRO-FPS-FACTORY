from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'emittedPerimeterSpans' in s
assert 'if(duplicateSpan){++roomVaultSkippedSpans;continue;}' in s
assert 'emittedPerimeterSpans.emplace_back(a,b);' in s
print('PASS undirected perimeter span deduplication')
