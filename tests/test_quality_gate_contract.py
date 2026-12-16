from pathlib import Path
import re
ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "engine/src/sector_demo.cpp").read_text(encoding="utf-8")
start = (ROOT / "START_HERE.bat").read_text(encoding="utf-8")
assert "--capture" in source and "CAPTURE_OK:" in source
assert "SDL_CreateSurfaceFrom" in source and "SDL_SaveBMP" in source
version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
assert "RETRO FPS FACTORY v%RFF_MENU_VERSION%" in start
assert "for /f" in start and "VERSION" in start
required = [
    "tools/quality_gate.py", "tools/build_msvc_cmd.bat",
    "tools/commands/BUILD_ONLY.bat", "tools/commands/BUILD_AND_LAUNCH.bat",
    "generator/build_game.py", "tests/test_quality_gate_contract.py",
]
for rel in required:
    assert (ROOT / rel).is_file(), f"Missing required quality-gate dependency: {rel}"
# Door/wall interaction contracts: preserve explicit toggles and opening/header geometry paths.
for token in ("sectorDoorHeaderVisible", "sectorPortalHeadersVisible", "wallQuad("):
    assert token in source, f"Expected renderer contract missing: {token}"
assert "SDLK_F10" in source and "SDLK_F11" in source and "SDLK_F12" in source
print("PASS: quality-gate packaging, frame capture and architecture diagnostic contracts")

quality_gate = (ROOT / "tools/quality_gate.py").read_text(encoding="utf-8")
assert "approved_visual_reference" in quality_gate
assert "No approved reference capture" in quality_gate
assert "test_v248_targeted.py" not in quality_gate

assert "native_cpp_regression_suite" in quality_gate
assert "tools/test_msvc_cmd.bat" in quality_gate
