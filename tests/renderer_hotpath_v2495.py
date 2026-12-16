from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'owned!=0 && roofFootprintIntersectsView(x,y,owned)' in s
assert 'const bool upperWest=w.upperFloor.tile(ux-1,uy)' in s
assert 'if(upperWest||upperEast||upperNorth||upperSouth)' in s
assert 'if(emitOpaqueWallBacking)' in s
assert 'const bool emitOpaqueWallBacking=gArchitectureDiagnosticMode!=2 && wallHasExposedFace;' in s
print('PASS renderer_hotpath_v2495')
