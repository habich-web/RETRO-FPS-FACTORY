#!/usr/bin/env python3
"""Room-by-room architectural submission inventory. Not a visibility oracle.

Uses the exact seed-18484 capture manifest and recorded primitive audit. Never
infers screen-space visibility from submitted OpenGL geometry.
"""
import argparse
import collections
import csv
import json
from pathlib import Path

EXPECTED = ('wall_or_portal', 'architectural_decoration', 'floor', 'ceiling')

def audit(primitives, manifest):
    views = json.loads(Path(manifest).read_text(encoding='utf-8-sig'))
    rooms = sorted(set(int(x['room']) for x in views.get('captures', []) if x.get('ok')))
    tally = collections.defaultdict(collections.Counter)
    invalid = 0
    with Path(primitives).open(newline='', encoding='utf-8-sig') as stream:
        for row in csv.DictReader(stream):
            try:
                room = int(row['room'])
                render_pass = row['render_pass']
                if room < 0 or not render_pass:
                    invalid += 1
                    continue
                tally[room][render_pass] += 1
            except (ValueError, KeyError, TypeError):
                invalid += 1
    results = []
    for room in rooms:
        counts = dict(sorted(tally[room].items()))
        flags = []
        if counts.get('architectural_decoration', 0) == 0:
            flags.append('NO_RECORDED_ARCHITECTURAL_DECORATION')
        flat_ceiling = counts.get('ceiling', 0)
        vaulted_roof = counts.get('vault_roof_geometry', 0)
        if flat_ceiling == 0 and vaulted_roof == 0:
            flags.append('NO_RECORDED_OVERHEAD_SURFACE_IN_CAPTURED_ROOM')
        elif flat_ceiling == 0 and vaulted_roof > 0:
            flags.append('VAULTED_ROOF_SUBMITTED_WITHOUT_FLAT_CEILING_EXPECTED')
        results.append({'room': room, 'recorded_primitive_count': sum(counts.values()),
                        'render_pass_counts': counts, 'overhead_submission': {'flat_ceiling_primitives': flat_ceiling, 'vault_roof_primitives': vaulted_roof, 'has_recorded_overhead_geometry': bool(flat_ceiling or vaulted_roof)}, 'flags': flags,
                        'submitted_geometry': 'RECORDED',
                        'screen_space_visibility': 'NOT_VERIFIED',
                        'occlusion_and_composition': 'NOT_VERIFIED'})
    global_passes = collections.Counter()
    for count in tally.values():
        global_passes.update(count)
    return {'status': 'SUBMISSION_AUDIT_ONLY',
            'seed': views.get('seed'), 'captured_rooms': rooms,
            'capture_status': views.get('status'), 'invalid_primitive_rows': invalid,
            'global_render_pass_counts': dict(sorted(global_passes.items())),
            'rooms': results,
            'priority': 'Investigate roof/ceiling submission and screen-space visibility in the captured rooms before adding decoration',
            'limitations': ['Submitted primitives are not proof of visible pixels',
                            'Vault roof geometry is recorded in its own pass, separately from flat ceiling surfaces',
                            'This report does not establish which historical upgrades are visible',
                            'Visual approval requires comparison of real Windows screenshots']}

def main():
    a = argparse.ArgumentParser()
    a.add_argument('--primitives', type=Path, required=True)
    a.add_argument('--manifest', type=Path, required=True)
    a.add_argument('--output', type=Path, required=True)
    args = a.parse_args()
    report = audit(args.primitives, args.manifest)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('ARCHITECTURE ROOM AUDIT:', report['status'], 'rooms=', report['captured_rooms'])
    for item in report['rooms']:
        print(' ROOM', item['room'], item['render_pass_counts'], 'flags=', item['flags'])
    return 0 if report['captured_rooms'] and report['invalid_primitive_rows'] == 0 else 2

if __name__ == '__main__':
    raise SystemExit(main())
