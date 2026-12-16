from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert s.count('"vault_roof")==0')==2
assert 'glColor3f(.70f,.66f,.60f);glTexCoord2d(p.x*.55,p.y*.55);v(p,zAt(p));' in s
b=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'solid_walls portals ceiling vault_roof lighting decoration' in b
sys.path.insert(0,str(root/'tools'))
from cathedral_multi_pass_attribution import PASSES
assert 'vault_roof' in PASSES and 'ceiling' in PASSES
print('PASS v2.66 vault roof isolation and material regression')
