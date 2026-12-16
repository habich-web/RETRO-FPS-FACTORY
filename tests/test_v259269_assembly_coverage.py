"""Source-level regression: expanded assembly candidates retain clearance checks."""
from pathlib import Path

src = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
assert "if(room.walls.size()<4)continue;" in src
assert "const unsigned family=(ri%2!=0 || ri%4==2)?2u:variation%5;" in src
assert "if(assemblySafe){" in src
assert "architecture::invalidOverlap(piece,existing,.20)" in src
assert "assemblyStats.doorwayRejected" in src
assert "if(!hideAssemblyMeshes)" in src
print("PASS: broader Gothic assembly coverage with existing clearance and A/B safeguards")
