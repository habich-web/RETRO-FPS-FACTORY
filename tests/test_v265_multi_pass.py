from pathlib import Path
import sys, tempfile, struct
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
for token in ('RETRO_FPS_ISOLATE_PASS', 'isolatePass=="solid_walls"', 'isolatePass=="portals"', 'isolatePass!="ceiling"', 'isolatePass=="lighting"', 'isolatePass!="decoration"'):
    assert token in s, token
bat=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'for %%P in (solid_walls portals ceiling vault_roof lighting decoration)' in bat
assert 'cathedral_multi_pass_attribution.py' in bat
sys.path.insert(0,str(root/'tools'))
from cathedral_multi_pass_attribution import analyze, PASSES, CAMERA
# Minimal 24-bit BMP: confirm valid numeric metrics and explicit missing status.
def bmp(path,r,g,b):
    w,h=3,3; stride=12; payload=bytes([b,g,r]*3+[0]*3)*h
    header=bytearray(54);header[:2]=b'BM'
    struct.pack_into('<I',header,2,54+len(payload));struct.pack_into('<I',header,10,54)
    struct.pack_into('<I',header,14,40);struct.pack_into('<ii',header,18,w,h)
    struct.pack_into('<H',header,26,1);struct.pack_into('<H',header,28,24)
    path.write_bytes(header+payload)
with tempfile.TemporaryDirectory() as d:
    d=Path(d)
    bmp(d/(CAMERA+'.bmp'),10,220,10)
    bmp(d/(CAMERA+'_without_solid_walls.bmp'),50,50,50)
    r=analyze(d)
    assert r['normal_green_percent']==100
    assert r['passes'][0]['green_percentage_point_reduction']==100
    assert r['passes'][1]['status']=='missing'
print('PASS v2.65 independent isolation flags and metric report')
