from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "std::clamp(fx-ix,0.,1.)" in s
assert "std::clamp(fz-iz,0.,1.)" in s
assert "std::isfinite(interpolated)?interpolated:h00" in s
assert "glBegin(GL_TRIANGLES);" in s
print("PASS roof triangle boundary safety")
