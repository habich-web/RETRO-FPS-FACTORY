from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'sectorDoorHeaderVisible=!sectorDoorHeaderVisible;' in s
assert 'RETRO FPS FACTORY 2.51.0' in s
print('targeted check PASS')
