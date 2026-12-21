#!/usr/bin/env python3
"""Locale-independent SHA256 manifest writer/verifier for executable or archive.

A matching hash establishes byte identity against a trusted manifest only;
it does not certify provenance, authenticity, or antivirus safety.
"""
import hashlib, pathlib, sys, re

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda:stream.read(1024*1024),b''):
            h.update(block)
    return h.hexdigest()

def main():
    if len(sys.argv)!=4 or sys.argv[1] not in ('write','verify'):
        print('Usage: artifact_hash.py write|verify executable manifest',file=sys.stderr);return 2
    action,exe,manifest=sys.argv[1],pathlib.Path(sys.argv[2]),pathlib.Path(sys.argv[3])
    if not exe.is_file():print('Missing executable:',exe,file=sys.stderr);return 3
    actual=digest(exe)
    if action=='write':
        manifest.write_text(actual+'\n',encoding='ascii')
        print('Recorded executable SHA256:',actual);return 0
    if not manifest.is_file():print('Missing manifest:',manifest,file=sys.stderr);return 4
    try:
        expected=manifest.read_text(encoding='ascii').strip().lower()
    except UnicodeDecodeError:
        print('Invalid SHA256 manifest',file=sys.stderr);return 5
    if not re.fullmatch(r'[0-9a-f]{64}',expected):print('Invalid SHA256 manifest',file=sys.stderr);return 5
    if actual!=expected:print('Executable SHA256 mismatch',file=sys.stderr);return 6
    print('Executable SHA256 verified');return 0

if __name__=='__main__':sys.exit(main())
