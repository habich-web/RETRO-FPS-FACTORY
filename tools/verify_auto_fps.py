"""Validate unattended real-game benchmark; reject missing/old/short data."""
import csv,sys,time
from pathlib import Path
p=Path(sys.argv[1])
if not p.is_file() or time.time()-p.stat().st_mtime>180:
    sys.exit('FAIL: missing or stale FPS CSV')
with p.open(newline='',encoding='utf-8-sig') as f:
    rows=list(csv.DictReader(f))
required={'elapsed_s','frames','average_fps','average_render_submit_ms','average_swap_wait_ms'}
if len(rows)<5 or not required.issubset(rows[0]):
    sys.exit('FAIL: incomplete benchmark (need >=5 five-second samples)')
if sum(float(r['elapsed_s']) for r in rows)<24 or sum(int(r['frames']) for r in rows)<50:
    sys.exit('FAIL: benchmark too short or invalid')
if any(float(r['average_fps'])<=0 for r in rows):
    sys.exit('FAIL: non-positive FPS sample')
frames=sum(int(r['frames']) for r in rows)
fps=sum(float(r['average_fps'])*int(r['frames']) for r in rows)/frames
print(f'PASS: {len(rows)} samples, {frames} frames, weighted FPS {fps:.2f}')
