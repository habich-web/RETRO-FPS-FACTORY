#!/usr/bin/env python3
"""Architecture integrity gate backed by executable production-code probes."""
from pathlib import Path
import json
from architecture_behavior_checks import audit
ROOT = Path(__file__).resolve().parents[1]


def main():
    checks, errors = audit(ROOT)
    passed = bool(checks) and all(checks.values())
    report = {'version': (ROOT/'VERSION').read_text().strip(),
              'kind': 'CPU architecture behavior (not visual or Windows graphics verification)',
              'passed': passed, 'checks': checks, 'errors': errors}
    path = ROOT/'reports/architectural_integrity_v2500.json'
    path.parent.mkdir(exist_ok=True)
    path.write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    for name, ok in checks.items():
        print('PASS' if ok else 'FAIL', name)
        if name in errors:
            print(errors[name])
    print('REPORT', path)
    return 0 if passed else 1


if __name__ == '__main__':
    raise SystemExit(main())
