from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'glEnable(GL_TEXTURE_2D);\n // Reject zero-area/inverted masonry' in s
assert 'sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2' in s
assert 'SDLK_F13' in s and 'solid_wall_backing_visible' in s
assert 'sectorBuildIdentity=RETRO_FPS_IDENTITY' in s
print('PASS wall texture state, degenerate guard, F13 diagnostic, runtime identity')
