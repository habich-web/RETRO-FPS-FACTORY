from pathlib import Path
import csv, sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from cathedral_wall_audit_summary import summarize

def test_wall_audit_summarizer(tmp_path):
    f=tmp_path/'audit.csv'
    with f.open('w',newline='') as h:
        w=csv.DictWriter(h,fieldnames='room wall neighbor role ax ay bx by low_a low_b high_a high_b material width max_height suspect_tall'.split())
        w.writeheader()
        w.writerow(dict(room='27',wall='4',role='sector_wall_or_portal',ax=0,ay=0,bx=2,by=0,low_a=0,low_b=0,high_a=4,high_b=4,material=6,width=2,max_height=4))
        w.writerow(dict(room='27',wall='5',role='bad',ax='nan',ay=0,bx=2,by=0,low_a=0,low_b=0,high_a=4,high_b=4,material=6,width=2,max_height=4))
    report=summarize(f)
    assert report['wall_submissions']==2
    assert report['invalid_rows']==1
    assert report['large_wall_candidates'][0]['area_proxy']==8

def test_capture_wires_actual_audit():
    s=(ROOT/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
    assert 'RETRO_FPS_WALL_AUDIT=1' in s
    assert 'cathedral_wall_audit_summary.py' in s
    assert 'sector_wall_surfaces.csv' in s

def test_release_version():
    assert tuple(map(int,(ROOT/'VERSION').read_text().strip().split('.'))) >= (2,107,0)
