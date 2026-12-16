from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "constexpr int kArchSegments=12" in s
assert "for(int side=0;side<4;++side)" in s
assert "for(int bay=-1;bay<=1;++bay)" in s
assert "// Decorative overhead geometry only" in s
assert s.count("void drawMonumentalCathedral(")==1
print("PASS: Gothic arcade source invariants")
