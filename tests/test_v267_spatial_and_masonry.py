from pathlib import Path
import sys, tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert 'const bool gothicCeiling=ceiling && !r.outdoor && (r.kind>=72 && r.kind<=79);' in s
assert 'gothicCeiling?art.basalt' in s
assert 'gothicCeiling?brightness*.88f' in s
assert 'gothicStone?c*.71f' in s
bat=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'cathedral_spatial_diagnostics.py' in bat
sys.path.insert(0,str(root/'tools'))
from cathedral_spatial_diagnostics import make_bmp,pixels,analyze
with tempfile.TemporaryDirectory() as t:
    folder=Path(t)
    original=[[(20,140,20) if x<4 else (80,80,80) for x in range(8)] for _ in range(6)]
    other=[[(80,80,80) for x in range(8)] for _ in range(6)]
    make_bmp(folder/'cathedral_room27_junction.bmp',original)
    make_bmp(folder/'cathedral_room27_junction_without_ceiling.bmp',other)
    assert pixels(folder/'cathedral_room27_junction.bmp')==original
    report=analyze(folder)
    assert report['pass_pixel_transitions'][2]['green_removed_pixels']>0
    assert (folder/'cathedral_green_location_map.bmp').exists()
    assert (folder/'cathedral_spatial_diagnostics.json').exists()
from cathedral_release_gate import evaluate
with tempfile.TemporaryDirectory() as t:
    folder=Path(t)
    summary=evaluate(folder)
    assert summary['views_captured']==0 and summary['warnings']
    assert summary['visual_quality_verified'] is False
print('PASS v2.67 cathedral stone and spatial diagnostics')
