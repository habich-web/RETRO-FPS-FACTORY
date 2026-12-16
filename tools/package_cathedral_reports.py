#!/usr/bin/env python3
"""Create one upload-ready cathedral evidence ZIP; retain original reports."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import zipfile
from datetime import datetime, timezone

REQUIRED = (
    'cathedral_primitive_candidates_seed18484.json',
    'cathedral_primitives_seed18484.csv',
    'cathedral_wall_candidates_seed18484.json',
    'cathedral_wall_surfaces_seed18484.csv',
    'cathedral_door_apertures_seed18484.csv',
    'cathedral_first_frame_seed18484.bmp',
    'cathedral_geometry_seed18484.csv',
    'cathedral_doorway_primitive_overlap_seed18484.json',
)
OPTIONAL = ('fast_dev_latest.json', 'quality_gate_v2_59_42.json', 'quality_gate_v2_59_40.json', 'quality_gate_v2_59_39.json', 'quality_gate_v2_59_38.json', 'quality_gate_v2_59_37.json', 'quality_gate_v2_59_36.json', 'cathedral_multiview_manifest.json', 'cathedral_multiview_pale_audit.json', 'quality_gate_v2_59_33.json', 'quality_gate_v2_59_34.json', 'quality_gate_v2_59_35.json', 'quality_gate_v2_59_32.json', 'architecture_self_validation_v2_59_33.json', 'architecture_self_validation_v2_59_34.json', 'architecture_self_validation_v2_59_35.json', 'architecture_self_validation_v2_59_32.json', 'white_slab_capture_audit.json', 'quality_gate_v2_59_29.json', 'architecture_self_validation_v2_59_29.json',
            'quality_gate_v2_59_28.json', 'architecture_self_validation_v2_59_28.json',
            'quality_gate_v2_59_27.json', 'architecture_self_validation_v2_59_27.json',
            'quality_gate_v2_59_26.json', 'architecture_self_validation_v2_59_26.json',
            'quality_gate_v2_59_25.json', 'architecture_self_validation_v2_59_25.json',
            'cathedral_room_audit.json', 'architecture_occlusion_audit.json', 'cathedral_visual_evidence.json', 'cathedral_screen_space_audit.json', 'cathedral_void_probe_audit.json', 'cathedral_surface_owner_audit.json', 'cathedral_green_owner_attribution.json', 'cathedral_depth_ownership_audit.json', 'build_timing_latest.json', 'architecture_capture_evidence.json',
            'architecture_failure_cases.json', 'cathedral_capture_preflight.json')

def current_quality_gate(folder: Path) -> str:
    """Include the exact current release report, never an old hard-coded version."""
    version = (Path(__file__).resolve().parents[1] / 'VERSION').read_text(encoding='utf-8').strip().replace('.', '_')
    return 'quality_gate_v' + version + '.json'


def quality_gate_summary(folder: Path) -> dict:
    """Expose full-gate failures in the upload manifest, not just console output."""
    path = folder / current_quality_gate(folder)
    if not path.is_file():
        return {'available': False, 'reason': 'current release report missing'}
    try:
        data = json.loads(path.read_text(encoding='utf-8-sig'))
        return {'available': True, 'summary': data.get('summary'),
                'failed_checks': [item.get('name', item.get('check', 'unknown')) for item in data.get('checks', [])
                                  if isinstance(item, dict) and str(item.get('status', '')).upper() in ('FAIL', 'FAILED')]}
    except (ValueError, OSError, UnicodeError) as exc:
        return {'available': False, 'reason': str(exc)}


def package(folder: Path, output: Path) -> dict:
    folder = folder.resolve()
    output = output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    status = {}
    for name in REQUIRED + (current_quality_gate(folder),) + OPTIONAL:
        path = folder / name
        if not path.is_file() or path.stat().st_size == 0:
            status[name] = 'MISSING_OR_EMPTY' if name in REQUIRED else 'OPTIONAL_NOT_FOUND'
            continue
        try:
            if name.endswith('.json'):
                with path.open(encoding='utf-8-sig') as f:
                    data = json.load(f)
                if name.startswith('cathedral_primitive_candidates') and (data.get('invalid_rows', 0) != 0 or sum(data.get('primitive_counts', {}).values()) == 0):
                    raise ValueError('primitive report contains invalid or zero analyzed rows')
            elif name.endswith('.csv'):
                with path.open(newline='', encoding='utf-8-sig') as f:
                    reader = csv.reader(f)
                    header = next(reader)
                    if len(header) < 2 or next(reader, None) is None:
                        raise ValueError('CSV has no data rows')
            elif name.endswith('.bmp'):
                with path.open('rb') as f:
                    if f.read(2) != b'BM':
                        raise ValueError('not a BMP image')
            status[name] = 'OK'
        except (ValueError, OSError, UnicodeError, json.JSONDecodeError, StopIteration) as exc:
            status[name] = 'INVALID: ' + str(exc)
    missing = [k for k in REQUIRED if status[k] != 'OK']
    # Every claimed view must exist and match the bytes captured by the executable.
    view_errors=[]
    view_manifest=folder/'cathedral_multiview_manifest.json'
    if status.get('cathedral_multiview_manifest.json')=='OK':
        views=json.loads(view_manifest.read_text(encoding='utf-8'))
        if views.get('status')!='CAPTURED' or len(views.get('captures',[]))!=8:
            view_errors.append('eight-view capture incomplete')
        for item in views.get('captures',[]):
            name=item.get('image','')
            path=folder/name
            if not name.startswith('cathedral_view_seed18484_room') or not name.endswith('.bmp') or not item.get('ok') or not path.is_file():
                view_errors.append('missing or invalid view: '+name)
            elif hashlib.sha256(path.read_bytes()).hexdigest()!=item.get('sha256'):
                view_errors.append('capture hash mismatch: '+name)
        upward=views.get('upward_captures',[])
        if len(upward)!=4 or views.get('upward_status')!='CAPTURED':
            view_errors.append('four roof-facing captures incomplete')
        for item in upward:
            name=item.get('image','')
            path=folder/name
            if (not name.startswith('cathedral_vault_seed18484_room') or not name.endswith('_pitch38.bmp')
                or '/' in name or '\\' in name or not item.get('ok') or not path.is_file()):
                view_errors.append('missing roof-facing view: '+name)
            elif hashlib.sha256(path.read_bytes()).hexdigest()!=item.get('sha256'):
                view_errors.append('roof-facing capture hash mismatch: '+name)
    else:
        view_errors.append('multiview manifest missing')
    identity_path=folder/'cathedral_executable_identity.txt'
    identity=identity_path.read_text(encoding='utf-8').strip() if identity_path.is_file() else ''
    expected='RETRO FPS FACTORY '+(Path(__file__).resolve().parents[1]/'VERSION').read_text(encoding='utf-8').strip()
    if identity!=expected:
        view_errors.append('executable identity missing or mismatched: '+repr(identity)+' expected '+repr(expected))
    executable=folder.parent/'dist/RetroFPS/retro_fps_sector_demo.exe'
    exe_sha256=hashlib.sha256(executable.read_bytes()).hexdigest() if executable.is_file() else None
    if not exe_sha256:
        view_errors.append('built cathedral executable missing for provenance')
    if status.get('cathedral_multiview_manifest.json')=='OK':
        if json.loads(view_manifest.read_text(encoding='utf-8')).get('executable_sha256')!=exe_sha256:
            view_errors.append('captured executable hash does not match packaged executable')
    proof_path=folder/'renderer_visibility_report.json'
    try:
        proof=json.loads(proof_path.read_text(encoding='utf-8'))
        if proof.get('status')!='PASS':view_errors.append('renderer A/B visibility proof did not pass')
        for proof_image in ('renderer_visibility_control.bmp','renderer_visibility_probe.bmp'):
            if not (folder/proof_image).is_file():view_errors.append('renderer visibility image missing: '+proof_image)
    except (OSError,ValueError):view_errors.append('renderer visibility report missing or invalid')
    geometry_proof=folder/'geometry_visibility_report.json'
    try:
        geometry_result=json.loads(geometry_proof.read_text(encoding='utf-8'))
        if geometry_result.get('status')!='PASS':view_errors.append('real geometry A/B probe not fully visible: '+str(geometry_result.get('status')))
        for geometry_name in ('geometry_visibility_control.bmp','geometry_visibility_walls.bmp','geometry_visibility_ceilings.bmp'):
            if not (folder/geometry_name).is_file():view_errors.append('geometry proof screenshot missing: '+geometry_name)
    except (OSError,ValueError):view_errors.append('real geometry proof report missing or invalid')
    manifest = {'executable_identity':identity, 'executable_sha256':exe_sha256, 'view_integrity_errors':view_errors, 'capture_coverage': 'SEE cathedral_multiview_manifest.json; no visual approval inferred', 'release': (Path(__file__).resolve().parents[1] / 'VERSION').read_text(encoding='utf-8').strip(), 'generated_utc': datetime.now(timezone.utc).isoformat(),
                'purpose': 'Cathedral geometry evidence; not visual approval',
                'status': 'INCOMPLETE' if missing or view_errors else 'READY',
                'required_missing_or_invalid': missing, 'files': status, 'quality_gate_report': current_quality_gate(folder), 'quality_gate_available': status.get(current_quality_gate(folder)) == 'OK', 'quality_gate_summary': quality_gate_summary(folder)}
    temp = output.with_suffix('.tmp')
    try:
        with zipfile.ZipFile(temp, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
            archive.writestr('READ_ME_FIRST.txt',
                'RETRO FPS FACTORY cathedral diagnostics\nUpload this entire ZIP to ChatGPT.\n'
                'The evidence is diagnostic only; it does not establish visual correctness.\n'
                'Status: ' + manifest['status'] + '\n')
            archive.writestr('MANIFEST.json', json.dumps(manifest, indent=2) + '\n')
            # Persist native compiler diagnostics even when compilation exits early.
            # These are evidence, not a claim that compilation succeeded.
            build_log=folder/'native_build_output.txt'
            if build_log.is_file():
                archive.write(build_log,'reports/native_build_output.txt')

            if identity_path.is_file():
                archive.write(identity_path, 'reports/cathedral_executable_identity.txt')
            for name in REQUIRED + (current_quality_gate(folder),) + OPTIONAL:
                if status[name] == 'OK':
                    archive.write(folder / name, 'reports/' + name)
            for proof_name in ('renderer_visibility_report.json','renderer_visibility_control.bmp','renderer_visibility_probe.bmp'):
                proof_file=folder/proof_name
                if proof_file.is_file() and proof_file.stat().st_size>0:
                    archive.write(proof_file,'reports/'+proof_name)
            for geometry_name in ('geometry_visibility_report.json','geometry_visibility_control.bmp','geometry_visibility_walls.bmp','geometry_visibility_ceilings.bmp'):
                geometry_file=folder/geometry_name
                if geometry_file.is_file() and geometry_file.stat().st_size>0:
                    archive.write(geometry_file,'reports/'+geometry_name)
            for image_path in sorted(folder.glob('architecture_visibility_room*_*.bmp')):
                if image_path.stat().st_size > 54 and image_path.read_bytes()[:2] == b'BM':
                    archive.write(image_path, 'reports/' + image_path.name)
            gallery_path=folder/'cathedral_visual_contact_sheet.bmp'
            if gallery_path.is_file() and gallery_path.stat().st_size>54 and gallery_path.read_bytes()[:2]==b'BM':
                archive.write(gallery_path,'reports/cathedral_visual_contact_sheet.bmp')
            manifest_path=folder/'cathedral_multiview_manifest.json'
            if status.get('cathedral_multiview_manifest.json')=='OK':
                with manifest_path.open(encoding='utf-8') as mf: views=json.load(mf)
                for item in views.get('captures',[]):
                    name=item.get('image','')
                    # Preserve valid raw images even if the manifest/provenance is incomplete.
                    # Never equate this diagnostic fallback with visual acceptance.
                    if item.get('ok') and name.startswith('cathedral_view_seed18484_room') and name.endswith('.bmp') and '/' not in name and '\\' not in name and (folder/name).is_file():
                        archive.write(folder/name,'reports/'+name)
                for item in views.get('upward_captures',[]):
                    name=item.get('image','')
                    if (item.get('ok') and name.startswith('cathedral_vault_seed18484_room')
                        and name.endswith('_pitch38.bmp') and '/' not in name and '\\' not in name
                        and (folder/name).is_file()):
                        archive.write(folder/name,'reports/'+name)
                for item in views.get('surface_owner_probes',[]):
                    name=item.get('image','')
                    if (item.get('ok') and name.startswith('cathedral_vault_seed18484_room')
                        and name.endswith('_pitch38_surface_owner.bmp') and '/' not in name and '\\' not in name
                        and (folder/name).is_file()):
                        archive.write(folder/name,'reports/'+name)
                for item in views.get('depth_occupancy_probes',[]):
                    name=item.get('image','')
                    if (item.get('ok') and name.startswith('cathedral_vault_seed18484_room')
                        and name.endswith('_pitch38_depth_occupancy.bmp') and '/' not in name and '\\' not in name
                        and (folder/name).is_file()):
                        archive.write(folder/name,'reports/'+name)
                for item in views.get('roof_ray_probes',[]):
                    name=item.get('log','')
                    if (item.get('ok') and name.startswith('cathedral_vault_seed18484_room')
                        and name.endswith('_pitch38_roof_ray_probe.txt') and '/' not in name and '\\' not in name
                        and (folder/name).is_file()):
                        archive.write(folder/name,'reports/'+name)
                for item in views.get('void_probes',[]):
                    name=item.get('image','')
                    if (item.get('ok') and name.startswith('cathedral_vault_seed18484_room')
                        and name.endswith('_pitch38_void_probe.bmp') and '/' not in name and '\\' not in name
                        and (folder/name).is_file()):
                        archive.write(folder/name,'reports/'+name)
            else:
                # Capture may have crashed before writing its manifest. Preserve
                # whatever complete BMPs exist for manual visual inspection.
                for path in sorted(folder.glob('cathedral_view_seed18484_room*_yaw*.bmp')):
                    if path.read_bytes()[:2]==b'BM' and path.stat().st_size>54:
                        archive.write(path,'reports/'+path.name)
        with zipfile.ZipFile(temp) as archive:
            if archive.testzip() is not None:
                raise ValueError('ZIP integrity check failed')
        os.replace(temp, output)
    finally:
        if temp.exists():
            temp.unlink()
    return manifest

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--reports', type=Path, default=Path('reports'))
    parser.add_argument('--output', type=Path, default=Path('reports/UPLOAD_TO_CHATGPT.zip'))
    args = parser.parse_args()
    result = package(args.reports, args.output)
    print('UPLOAD PACKAGE:', args.output)
    print('PACKAGE STATUS:', result['status'])
    for name in result['required_missing_or_invalid']:
        print('MISSING/INVALID:', name)
    print('UPLOAD THIS ONE ZIP FILE TO CHATGPT.')
    raise SystemExit(0 if result['status'] == 'READY' else 2)
