from pathlib import Path
import importlib.util
import struct
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root/'engine/src/sector_demo.cpp').read_text()
batch = (root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'sectorOrnamentVisible && !isolateCathedralArchitecture' in source
assert 'RETRO_FPS_ISOLATE_ARCHITECTURE' in source
assert 'set "RETRO_FPS_ISOLATE_ARCHITECTURE=1"' in batch
assert 'set "RETRO_FPS_ISOLATE_ARCHITECTURE="' in batch
assert 'cathedral_pass_attribution.py' in batch
spec=importlib.util.spec_from_file_location('pass_attribution',root/'tools/cathedral_pass_attribution.py')
mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
with tempfile.TemporaryDirectory() as temp:
    folder=Path(temp)
    header=bytearray(54);header[:2]=b'BM'
    struct.pack_into('<I',header,10,54);struct.pack_into('<I',header,14,40)
    struct.pack_into('<ii',header,18,3,3);struct.pack_into('<HH',header,26,1,24)
    for name,pixel in [('cathedral_room27_junction.bmp',(10,200,20)),('cathedral_room27_junction_without_architecture.bmp',(80,70,80))]:
        row=bytes(pixel)*3+b'\x00'*3
        body=row*3
        struct.pack_into('<I',header,2,54+len(body))
        (folder/name).write_bytes(header+body)
    report=mod.analyze(folder)
    assert report['normal_green_percent']==100
    assert report['without_architecture_green_percent']==0
    assert report['changed_percent']==100
print('PASS v2.64: pass isolation and color-difference analysis')
