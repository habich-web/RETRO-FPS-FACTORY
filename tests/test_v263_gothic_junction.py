from pathlib import Path
import importlib.util
import struct
import tempfile

root = Path(__file__).resolve().parents[1]
s = (root / 'engine/src/sector_demo.cpp').read_text()
assert 'const auto jointSkin=[&](sector::V a,sector::V b,double za,double zb)' in s
assert 'jointSkin(p0,pm,b0,bm);' in s
assert 'jointSkin(pm,p1,bm,b1);' in s
assert 'wallQuad(b+nudge,a+nudge,zb,za,high,high,wall.material,art);' in s
assert 'const bool gothicStone=(r.kind==72 || r.kind==73);' in s
assert 'cathedral_visual_audit.py' in (root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
spec = importlib.util.spec_from_file_location('audit', root/'tools/cathedral_visual_audit.py')
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
with tempfile.TemporaryDirectory() as tmp:
    bmp = Path(tmp)/'cathedral_quick_latest.bmp'
    # 3x3 green uncompressed BMP, rows padded to 12 bytes.
    px = bytes((10,200,20))*3 + b'\x00'*3
    body = px*3
    header = bytearray(54)
    header[:2] = b'BM'
    struct.pack_into('<I',header,2,54+len(body))
    struct.pack_into('<I',header,10,54)
    struct.pack_into('<I',header,14,40)
    struct.pack_into('<ii',header,18,3,3)
    struct.pack_into('<HH',header,26,1,24)
    bmp.write_bytes(header+body)
    result = mod.audit(bmp,bmp)
    assert result['green_percent'] == 100.0
    assert result['changed_percent'] == 0.0
    assert len(mod.main(tmp)['views']) == 1
print('PASS v2.63: two-sided subdivided seams, Gothic material selection, BMP audit')
