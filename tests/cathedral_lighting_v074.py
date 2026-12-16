from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "setRoomLights(r,game.factorySeed)" in s
assert "litWallVertex(a,lowA" in s
assert "roomLights.clear();" in s
print("cathedral lighting source checks passed")
