import csv
import json
from pathlib import Path
from tools.audit_cathedral_rooms import audit

def test_captured_room_counts(tmp_path):
    primitives = tmp_path/'primitives.csv'
    with primitives.open('w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=['room', 'render_pass'])
        writer.writeheader()
        writer.writerows([{'room':27,'render_pass':'wall_or_portal'},
                          {'room':27,'render_pass':'architectural_decoration'},
                          {'room':39,'render_pass':'ceiling'}])
    manifest = tmp_path/'views.json'
    manifest.write_text(json.dumps({'seed':18484,'status':'CAPTURED', 'captures':[
        {'room':27,'ok':True}, {'room':39,'ok':True}]}))
    result = audit(primitives, manifest)
    assert result['captured_rooms'] == [27,39]
    assert result['rooms'][0]['render_pass_counts']['architectural_decoration'] == 1
    assert 'NO_PRIMITIVES_TAGGED_CEILING_IN_CAPTURED_ROOM' in result['rooms'][0]['flags']
    assert result['rooms'][0]['screen_space_visibility'] == 'NOT_VERIFIED'
    assert result['rooms'][1]['render_pass_counts']['ceiling'] == 1
    assert result['invalid_primitive_rows'] == 0

def test_packaging_and_capture_wiring():
    root=Path(__file__).resolve().parents[1]
    assert 'cathedral_room_audit.json' in (root/'tools/package_cathedral_reports.py').read_text()
    assert 'audit_cathedral_rooms.py' in (root/'tools/commands/TEST_CATHEDRAL.bat').read_text()
