"""Bundle reproducible cathedral evidence into a single ZIP for sharing."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, BadZipFile
import sys
root=Path(__file__).resolve().parents[1]
source=root/'reports'/'cathedral_visual'
output=root/'reports'/'CATHEDRAL_SEND_TO_CHATGPT.zip'
required=['cathedral_quick_latest.bmp','cathedral_room27_junction.bmp',
          'cathedral_room39_junction.bmp','cathedral_spatial_diagnostics.json']
missing=[x for x in required if not (source/x).is_file() or (source/x).stat().st_size==0]
if missing:
    sys.exit('ERROR: Missing current capture evidence: '+', '.join(missing))
# Require new matching owner images and completed attribution, not merely
# old normal captures. This is the actual CAPTURE_AND_SEND ZIP path.
import json
import math
manifest_file=source/'cathedral_multiview_manifest.json'
attribution_file=source/'cathedral_green_owner_attribution.json'
if not manifest_file.is_file() or not attribution_file.is_file():
    sys.exit('ERROR: Missing ownership manifest or attribution report')
manifest=json.loads(manifest_file.read_text())
attribution=json.loads(attribution_file.read_text())
probes=manifest.get('surface_owner_probes',[])
if len(probes)!=4 or not all(p.get('ok') and (source/p['image']).is_file() for p in probes):
    sys.exit('ERROR: Incomplete current surface-owner captures')
if attribution.get('status')!='MEASURED' or attribution.get('expected_pairs')!=4:
    sys.exit('ERROR: Green ownership attribution not measured')
# Include the latest real-game FPS report in the SAME handover archive.
# This is optional because screenshot capture does not itself run the game.
# Record missing/stale status explicitly instead of silently implying an FPS test.
from datetime import datetime, timezone
import csv
fps=root/'reports'/'retro_fps_sector_fps.csv'
fps_status={'included':False,'status':'NOT_AVAILABLE','path':'reports/retro_fps_sector_fps.csv','automatic':True}
if fps.is_file() and fps.stat().st_size:
    with fps.open(newline='',encoding='utf-8-sig') as stream:
        reader=csv.reader(stream)
        header=next(reader,[])
        rows=list(reader)
    if not header or len(rows)<5 or (datetime.now(timezone.utc).timestamp()-fps.stat().st_mtime)>180:
        fps_status['status']='EMPTY_OR_INVALID'
    else:
        fps_status.update(included=True,status='INCLUDED',rows=len(rows),
                          modified_utc=datetime.fromtimestamp(fps.stat().st_mtime,timezone.utc).isoformat(),
                          note='Fresh unattended benchmark from this same capture run.')
if not fps_status['included']:
    sys.exit('ERROR: Fresh automatic FPS benchmark is mandatory: '+fps_status['status'])
# Include the actual OpenGL device and display context with the CSV so the owner
# does not need to inspect console logs or guess the graphics card/resolution.
distribution=root/'reports'/'fps_frame_distribution.txt'
if not distribution.is_file() or distribution.stat().st_size==0:
    sys.exit('ERROR: Missing per-frame FPS distribution report')
distribution_text=distribution.read_text(encoding='utf-8-sig').strip()
import re
match=re.fullmatch(r'FPS_FRAME_DISTRIBUTION: frames=([1-9][0-9]{0,5}) median_ms=([0-9]+\.[0-9]{6}) p95_ms=([0-9]+\.[0-9]{6}) one_percent_low_fps=(unavailable|[0-9]+\.[0-9]{6})(?: slowest_frames=([1-9][0-9]*))?',distribution_text)
if not match:
    sys.exit('ERROR: Invalid or incomplete per-frame FPS distribution report')
count=int(match[1])
median,p95=float(match[2]),float(match[3])
if not (count<=131072 and math.isfinite(median) and math.isfinite(p95) and 0<median<=p95):
    sys.exit('ERROR: Invalid frame count or timing values')
if count<100:
    if match[4]!='unavailable' or match[5] is not None:
        sys.exit('ERROR: Invalid small-sample FPS distribution')
elif (match[4]=='unavailable' or not math.isfinite(float(match[4])) or
      float(match[4])<=0 or match[5] is None or int(match[5])!=(count+99)//100):
    sys.exit('ERROR: Invalid slow-frame distribution')
device=root/'reports'/'fps_device_info.txt'
if not device.is_file() or device.stat().st_size==0:
    sys.exit('ERROR: Missing FPS graphics-device context report')
device_text=device.read_text(encoding='utf-8-sig')
if 'FPS_BENCHMARK_DEVICE:' not in device_text or 'FPS_BENCHMARK_CONTEXT:' not in device_text:
    sys.exit('ERROR: Incomplete FPS graphics-device context report')
summary=root/'reports'/'fps_summary.json'
if not summary.is_file() or summary.stat().st_size==0:
    sys.exit('ERROR: Missing fresh FPS summary JSON')
now=datetime.now(timezone.utc).timestamp()
if (now-distribution.stat().st_mtime)>180 or abs(distribution.stat().st_mtime-fps.stat().st_mtime)>180:
    sys.exit('ERROR: FPS frame distribution does not match the fresh benchmark window')
if (now-device.stat().st_mtime)>180 or abs(device.stat().st_mtime-fps.stat().st_mtime)>180:
    sys.exit('ERROR: FPS device context does not match the fresh benchmark window')
if (now-summary.stat().st_mtime)>180 or abs(summary.stat().st_mtime-fps.stat().st_mtime)>180:
    sys.exit('ERROR: FPS summary does not match the fresh benchmark window')
try:
    summary_data=json.loads(summary.read_text(encoding='utf-8-sig'))
    if (not isinstance(summary_data,dict) or
        not isinstance(summary_data.get('samples'),int) or summary_data['samples']!=len(rows) or
        not isinstance(summary_data.get('weighted_average_fps'),(int,float)) or
        not math.isfinite(summary_data['weighted_average_fps']) or summary_data['weighted_average_fps']<=0):
        raise ValueError('invalid summary fields')
except (OSError,ValueError,TypeError) as exc:
    sys.exit('ERROR: Invalid FPS summary JSON: '+str(exc))
files=sorted(p for p in source.iterdir() if p.is_file() and p.suffix.lower() in {'.bmp','.json','.txt','.log','.csv','.md'})
if output.exists():output.unlink()
with ZipFile(output,'w',ZIP_DEFLATED,compresslevel=6) as z:
    for p in files:z.write(p,'cathedral_visual/'+p.name)
    if fps_status['included']:
        z.write(fps,'performance/retro_fps_sector_fps.csv')
        z.write(device,'performance/fps_device_info.txt')
        z.write(distribution,'performance/fps_frame_distribution.txt')
        z.write(summary,'performance/fps_summary.json')
    z.writestr('performance/fps_report_status.json',json.dumps(fps_status,indent=2)+'\n')
    version=(root/'VERSION').read_text().strip()
    z.writestr('READ_ME.txt',f'RETRO FPS FACTORY {version} - Windows renderer captures.\nFixed seed 18484.\nGenerated by CAPTURE_AND_SEND.bat.\nFresh 30-second automatic FPS benchmark is mandatory and included.\n')
with ZipFile(output) as z:
    bad=z.testzip()
    if bad:sys.exit('ERROR: ZIP verification failed: '+bad)
print('FPS report:',fps_status['status'])
print('VERIFIED:',output,'files:',len(files),'bytes:',output.stat().st_size)
