from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
begin=s[s.index(" void begin(const World& w){"):s.index(" void end(){active=false;world=nullptr;}")]
assert "if(++paletteEpoch==0)" in begin
assert begin.index("if(++paletteEpoch==0)") < begin.index("if(++frameEpoch==0)")
assert "std::fill(purposeReady.begin(),purposeReady.end(),0u);" in begin
assert "std::fill(materialReady.begin(),materialReady.end(),0u);" in begin
assert "paletteEpoch=1;" in begin
assert "if(++paletteEpoch==0)" in s[s.index(" void ensurePalette(int value){"):s.index("};\nArchitecturalQueryCache")]
print("PASS palette_epoch_invalidation_every_frame")
print("PASS palette_epoch_rollover")
print("PASS intra_frame_palette_switch")
