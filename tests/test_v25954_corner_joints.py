from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'mitred corner clearance' in s
assert 'const double xStart=' in s and 'const double yStart=' in s
assert 'architecturalTexturedBox(xStart,.989,y+.055,xEnd,.994,y+.071)' in s
assert 'architecturalTexturedBox(x+.055,.989,yStart,x+.071,.994,yEnd)' in s
print('PASS v2.59.54 shadow joint corner intersection bounds (source only)')
