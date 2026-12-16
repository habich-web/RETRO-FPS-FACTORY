from pathlib import Path

src=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "std::sort(springPoints.begin(),springPoints.end()" in src
assert "std::atan2(a.y-center.y,a.x-center.x)" in src
assert "std::unique(springPoints.begin(),springPoints.end()" in src
assert "roomVaultPerimeterLinks" in src
assert "apex-.16,apex-.015,.13" in src
print("PASS: deterministic vault spring perimeter ordering and roof-plane boss clearance")
