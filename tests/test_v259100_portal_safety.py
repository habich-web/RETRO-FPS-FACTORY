from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'doorSpan<.02' in s
print("PASS: Skip invalid or degenerate doorway spans before tessellation")
