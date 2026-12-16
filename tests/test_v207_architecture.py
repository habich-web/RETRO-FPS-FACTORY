from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "RETRO FPS FACTORY 2.07.0" in s
assert all("case '%s':" % d in s for d in range(10))
assert "v2.05: coffer side returns" in s
assert "SDLK_F8" in s and "SDLK_F9" in s
print("PASS v207 source checks")
