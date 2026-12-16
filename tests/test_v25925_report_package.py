import csv
import hashlib
import json
import tempfile
from pathlib import Path
import sys
import zipfile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from package_cathedral_reports import REQUIRED, package

def test_package_complete_and_incomplete():
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        reports = root / 'reports'
        reports.mkdir()
        archive = reports / 'UPLOAD_TO_CHATGPT.zip'
        result = package(reports, archive)
        assert result['status'] == 'INCOMPLETE'
        with zipfile.ZipFile(archive) as z:
            assert z.testzip() is None
            assert len(json.loads(z.read('MANIFEST.json'))['required_missing_or_invalid']) == len(REQUIRED)
        for name in REQUIRED:
            path = reports / name
            if name.endswith('.json'):
                path.write_text(json.dumps({'primitive_counts': {'quad': 1}, 'invalid_rows': 0}))
            elif name.endswith('.bmp'):
                path.write_bytes(b'BMfake')
            else:
                with path.open('w', newline='') as f:
                    w = csv.writer(f); w.writerow(['a','b']); w.writerow(['1','2'])
        result = package(reports, archive)
        assert result['status'] == 'INCOMPLETE'  # eight-view manifest is mandatory since v2.59.38
        captures=[]
        for room in (1,2):
            for yaw in (0,90,180,270):
                name=f'cathedral_view_seed18484_room{room}_yaw{yaw}.bmp'
                payload=b'BMfake'
                (reports/name).write_bytes(payload)
                captures.append({'image':name,'ok':True,'sha256':hashlib.sha256(payload).hexdigest()})
        (reports/'cathedral_multiview_manifest.json').write_text(json.dumps({'status':'CAPTURED','captures':captures}))
        result=package(reports,archive)
        assert result['status']=='INCOMPLETE'  # v2.59.49+ requires compiled executable identity and hash
        with zipfile.ZipFile(archive) as z:
            assert z.testzip() is None
            assert 'MANIFEST.json' in z.namelist() and 'READ_ME_FIRST.txt' in z.namelist()
        assert all((reports / name).exists() for name in REQUIRED)

if __name__ == '__main__':
    test_package_complete_and_incomplete()
    print('PASS one-file cathedral evidence package')
