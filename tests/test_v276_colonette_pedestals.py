from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('const bool shaftPlaced=vaultBlock(')==2
assert s.count('if(shaftPlaced){')==2
assert s.count('colonetteLow-.095,colonetteLow-.035,.15')==2
assert s.count('colonetteLow-.045,colonetteLow+.035,.13')==2
print('PASS colonnettes and supported pedestals')
