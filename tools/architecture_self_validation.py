#!/usr/bin/env python3
"""Release-aware architecture behavior evidence; visual approval stays separate."""
import hashlib
import json
from pathlib import Path
from architecture_behavior_checks import audit
ROOT = Path(__file__).resolve().parents[1]
SEEDS = (18484, 24001, 65123, 98317, 125829)


def main():
    checks, errors = audit(ROOT)
    release = (ROOT/'VERSION').read_text().strip()
    failures = dict.fromkeys(('door_missing', 'ceiling_gap', 'white_slab'), 'UNVERIFIED_RUNTIME')
    report = {'release': release, 'kind': 'architecture CPU behavior watchdog',
              'behavior_checks': checks, 'behavior_checks_passed': bool(checks) and all(checks.values()),
              'errors': errors, 'known_visual_defects': failures, 'regression_seeds': list(SEEDS),
              'renderer_sha256': hashlib.sha256((ROOT/'engine/src/renderer.cpp').read_bytes()).hexdigest(),
              'visual_approval': 'BLOCKED',
              'note': 'CPU probes do not certify rendered output; listed seeds are capture targets, not executed worlds.'}
    path = ROOT/('reports/architecture_self_validation_v'+release.replace('.', '_')+'.json')
    path.parent.mkdir(exist_ok=True)
    path.write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    (ROOT/'reports/architecture_failure_cases.json').write_text(json.dumps(
        {'seeds': list(SEEDS), 'open_defects': failures, 'requires_windows_capture': True}, indent=2)+'\n', encoding='utf-8')
    for name, ok in checks.items():
        print('PASS' if ok else 'FAIL', name)
        if name in errors:
            print(errors[name])
    print('BLOCKED visual approval: known defects need verified Windows captures')
    print('REPORT', path)
    return 0 if report['behavior_checks_passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
