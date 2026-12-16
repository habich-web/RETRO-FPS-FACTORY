from pathlib import Path
p=Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp"
s=p.read_text()
assert "v1.13: stepped load-bearing-looking pilaster relief" in s
assert "if(high<=low)continue;" in s
assert "if(capHigh>capLow)" in s
assert "Decorative only: solid" in s
assert "cathedral::hasVaultCanopy" in s
assert (p.parents[2]/"tools/build_msvc_cmd.bat").exists()
assert (p.parents[2]/"generator/build_game.py").exists()
print("v1.13 pilaster source and package smoke checks: PASS")
