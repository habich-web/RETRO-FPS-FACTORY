"""RETRO FPS FACTORY incremental transfer, Python 3.9+ standard library.

Local state is deliberately outside exported source scope. Never execute package content.
"""
import argparse
import datetime as dt
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parent.parent
STATE = ROOT / 'reports' / 'chatgpt_sync'
BASELINE = STATE / 'baseline.json'
EXCLUDED_DIRS = {'.git', '.venv', 'venv', '__pycache__', '.pytest_cache', '.mypy_cache', 'node_modules', 'build', 'dist', 'logs', 'reports', '.vs', '.idea', 'cache', 'generated'}
EXCLUDED_SUFFIXES = {'.exe', '.dll', '.pdb', '.obj', '.o', '.pyc', '.zip', '.7z', '.mp4', '.bmp', '.png', '.jpg', '.jpeg', '.wav', '.ogg', '.mp3', '.lib', '.a'}
MAX_FILE = 8 * 1024 * 1024
MAX_TOTAL = 120 * 1024 * 1024


def digest(data):
    return hashlib.sha256(data).hexdigest()


def safe_path(name):
    if not isinstance(name, str) or not name or '\\' in name or ':' in name or '\x00' in name:
        raise ValueError('Unsafe path')
    p = PurePosixPath(name)
    if p.is_absolute() or any(part in ('', '.', '..') for part in name.split('/')):
        raise ValueError('Unsafe path')
    if p.parts[0].lower() in EXCLUDED_DIRS or any(part.lower() in EXCLUDED_DIRS for part in p.parts[:-1]):
        raise ValueError('Excluded path')
    if p.suffix.lower() in EXCLUDED_SUFFIXES or p.name.startswith('.'):
        raise ValueError('Excluded file')
    return p


def tracked_files():
    out = {}
    for base, dirs, files in os.walk(ROOT):
        dirs[:] = sorted(d for d in dirs if d.lower() not in EXCLUDED_DIRS and not (Path(base)/d).is_symlink())
        for filename in sorted(files):
            path = Path(base) / filename
            if path.is_symlink() or not path.is_file():
                continue
            rel = path.relative_to(ROOT).as_posix()
            try:
                safe_path(rel)
            except ValueError:
                continue
            if path.stat().st_size > MAX_FILE:
                continue
            out[rel] = digest(path.read_bytes())
    return out


def load_baseline():
    if not BASELINE.exists():
        return None
    obj = json.loads(BASELINE.read_text(encoding='utf-8'))
    if obj.get('format') != 1 or not isinstance(obj.get('files'), dict):
        raise ValueError('Invalid baseline format')
    return obj


def save_baseline(files):
    STATE.mkdir(parents=True, exist_ok=True)
    data = {'format': 1, 'files': files}
    temp = BASELINE.with_suffix('.tmp')
    temp.write_text(json.dumps(data, indent=2, sort_keys=True), encoding='utf-8')
    os.replace(temp, BASELINE)


def init():
    if BASELINE.exists():
        print('Baseline already exists; no changes made.')
        return
    files = tracked_files()
    save_baseline(files)
    print(f'Baseline initialized: {len(files)} source files. Future exports include changes only.')


def export(output):
    base = load_baseline()
    if base is None:
        raise ValueError('No baseline. Run --init first (does not export existing changes).')
    current = tracked_files()
    before = base['files']
    updates = {k: v for k, v in current.items() if before.get(k) != v}
    deleted = sorted(k for k in before if k not in current)
    if not updates and not deleted:
        print('No source changes since last export.'); return
    total = sum((ROOT / k).stat().st_size for k in updates)
    if total > MAX_TOTAL:
        raise ValueError('Changed files exceed 120 MB. Review large files or split transfer.')
    manifest = {'format': 1, 'created_utc': dt.datetime.now(dt.timezone.utc).isoformat(),
                'base_id': digest(json.dumps(before, sort_keys=True).encode()),
                'updates': [{'path': k, 'old_sha256': before.get(k), 'new_sha256': v} for k, v in sorted(updates.items())],
                'deletions': [{'path': k, 'old_sha256': before[k]} for k in deleted],
                'new_baseline': current}
    output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(output, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        z.writestr('manifest.json', json.dumps(manifest, indent=2, sort_keys=True))
        for rel in sorted(updates):
            z.write(ROOT / rel, 'files/' + rel)
    with zipfile.ZipFile(output) as z:
        assert z.testzip() is None
    # Save new baseline only after successful, validated ZIP creation.
    save_baseline(current)
    print(f'Exported {len(updates)} updated files, {len(deleted)} deletions: {output}')
    print('Keep this ZIP until the receiving side confirms it was applied. Baseline advanced.')


def target_path(rel):
    safe_path(rel)
    p = ROOT.joinpath(*PurePosixPath(rel).parts)
    resolved = p.resolve(strict=False)
    if not resolved.is_relative_to(ROOT.resolve()):
        raise ValueError('Path escapes engine directory')
    return p


def apply(package):
    with zipfile.ZipFile(package) as z:
        if z.testzip() is not None:
            raise ValueError('Corrupt ZIP')
        names = z.namelist()
        if len(names) != len(set(names)) or 'manifest.json' not in names:
            raise ValueError('Duplicate ZIP entries or missing manifest')
        manifest = json.loads(z.read('manifest.json'))
        if manifest.get('format') != 1:
            raise ValueError('Unsupported format')
        updates = manifest['updates']; deletions = manifest['deletions']
        paths = [x['path'] for x in updates + deletions]
        if len(paths) != len(set(paths)):
            raise ValueError('Duplicate update paths')
        expected = {'manifest.json'} | {'files/' + x['path'] for x in updates}
        if set(names) != expected:
            raise ValueError('Unexpected ZIP contents')
        if sum(z.getinfo('files/' + x['path']).file_size for x in updates) > MAX_TOTAL:
            raise ValueError('Package too large')
        staged = {}
        for entry in updates:
            rel = entry['path']; dest = target_path(rel)
            data = z.read('files/' + rel)
            if len(data) > MAX_FILE or digest(data) != entry['new_sha256']:
                raise ValueError('File hash/size mismatch: ' + rel)
            old = entry['old_sha256']
            if (digest(dest.read_bytes()) if dest.is_file() else None) != old:
                raise ValueError('Local source differs, refusing overwrite: ' + rel)
            staged[rel] = data
        for entry in deletions:
            dest = target_path(entry['path'])
            if not dest.is_file() or digest(dest.read_bytes()) != entry['old_sha256']:
                raise ValueError('Local source differs, refusing deletion: ' + entry['path'])
        # Preflight completed; take a recovery backup of every file to be modified.
        stamp = dt.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
        backup = STATE / 'backups' / stamp
        for rel in paths:
            dest = target_path(rel)
            if dest.is_file():
                copy = backup / rel
                copy.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(dest, copy)
        try:
            for rel, data in staged.items():
                dest = target_path(rel)
                dest.parent.mkdir(parents=True, exist_ok=True)
                fd, tmp = tempfile.mkstemp(prefix='.rff-', dir=dest.parent)
                try:
                    with os.fdopen(fd, 'wb') as f: f.write(data)
                    os.replace(tmp, dest)
                finally:
                    if os.path.exists(tmp): os.unlink(tmp)
            for entry in deletions:
                target_path(entry['path']).unlink()
        except Exception:
            for rel in paths:
                dest = target_path(rel); saved = backup / rel
                if saved.is_file():
                    dest.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(saved, dest)
                elif dest.exists():
                    dest.unlink()
            raise
        print(f'Applied {len(updates)} updates and {len(deletions)} deletions. Backup: {backup}')
        print('Run project build and tests before accepting this as a release.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument('--init', action='store_true')
    group.add_argument('--export', metavar='ZIP', type=Path)
    group.add_argument('--apply', metavar='ZIP', type=Path)
    args = parser.parse_args()
    try:
        if args.init: init()
        elif args.export: export(args.export.resolve())
        else: apply(args.apply.resolve())
    except (ValueError, OSError, KeyError, zipfile.BadZipFile) as e:
        print('ERROR:', e, file=sys.stderr)
        sys.exit(1)

if __name__ == '__main__': main()
