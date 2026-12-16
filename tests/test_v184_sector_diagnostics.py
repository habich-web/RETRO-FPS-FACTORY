from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert 'SDLK_F8' in s and 'SDLK_F9' in s
assert 'sectorArchitectureDiagnostic==1' in s
assert 'if(sectorArchitectureDiagnostic!=2)wallQuad' in s
assert 'hudText(sectorBuildIdentity' in s
assert 'RETRO FPS FACTORY' in s and '2.13.0' in s
assert 'architecture(r,i,art' in s
assert 'retro_fps_sector_demo.exe' in (root/'LAUNCH_GAME.bat').read_text()
assert '--seed 18484' in (root/'tools/commands/TEST_CATHEDRAL.bat').read_text()
print('PASS: sector executable diagnostics, visible build identity, and reproducible launch are wired')
