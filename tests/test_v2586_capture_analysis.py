from pathlib import Path
import tempfile,struct,sys
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'tools'))
from architecture_capture_evidence import bmp_metrics,collect
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp)/'sample.bmp';w=8;h=8;stride=w*3
 header=bytearray(54);header[:2]=b'BM';struct.pack_into('<I',header,2,54+stride*h);struct.pack_into('<I',header,10,54);struct.pack_into('<I',header,14,40);struct.pack_into('<iiHH',header,18,w,h,1,24)
 p.write_bytes(header+bytes([160,160,160])*w*h)
 m=bmp_metrics(p);assert m['pale_neutral_fraction']==1.0
 p.write_bytes(p.read_bytes()[:-1]);
 try:bmp_metrics(p);assert False,'truncation undetected'
 except ValueError:pass
 report=collect(Path(tmp)/'absent.exe',seeds=(18484,),out=Path(tmp)/'evidence.json')
 assert report['captured']==0 and report['visual_approval']=='BLOCKED'
print('PASS: deterministic BMP metrics, malformed BMP rejection, missing runtime evidence BLOCKED')
