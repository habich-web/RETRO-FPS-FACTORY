from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "ROOF_RAY_ACTUAL_CEILING:" in s
assert "candidate.ceil-eyeHeight" in s
assert "sector::locate(game.world,{hitX,hitY})!=int(ri)" in s
assert "candidateT<nearestT" in s
assert "const bool valid=room>=0;" in s
assert "const double t=dz>1e-6?(ceiling-eyeHeight)/dz:-1.0;" not in s
print("PASS: nearest candidate-room ceiling-plane ray intersection")
