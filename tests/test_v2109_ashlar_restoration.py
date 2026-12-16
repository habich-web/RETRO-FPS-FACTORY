from pathlib import Path
s=Path('engine/src/sector_demo.cpp').read_text()
assert 'v2.109: Restore the cut-stone ashlar rhythm' in s
assert 'if(panelHigh>panelLow+1.45 && half>.48' in s
assert 'const int joints=(course%2==0)?3:2;' in s
assert 'segment(at,bottom,at,top,.014);' in s
assert 'if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;' in s
