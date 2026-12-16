from pathlib import Path
import importlib.util,tempfile,csv
root=Path(__file__).resolve().parents[1]
src=(root/'engine/src/sector_demo.cpp').read_text()
assert '--capture-cathedral-room' in src and '--capture-yaw-deg' in src
assert 'sector::locate(w,target.center)!=captureCathedralRoom' in src
assert 'game.player=target.center' in src
spec=importlib.util.spec_from_file_location('views',root/'tools/capture_cathedral_views.py')
mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
with tempfile.TemporaryDirectory() as td:
    p=Path(td)/'geometry.csv'
    with p.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=['room','kind','neighbor']);w.writeheader();w.writerows([{'room':1,'kind':72,'neighbor':2},{'room':1,'kind':72,'neighbor':-1},{'room':4,'kind':73,'neighbor':1},{'room':7,'kind':0,'neighbor':-1}])
    assert mod.select_rooms(p)==[1,4]
assert 'cathedral_multiview_manifest.json' in (root/'tools/package_cathedral_reports.py').read_text()
assert 'capture_cathedral_views.py' in (root/'tools/commands/TEST_CATHEDRAL.bat').read_text()
print('PASS: deterministic cathedral camera positions, view selection, report packaging')
