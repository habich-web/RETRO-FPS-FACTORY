#!/usr/bin/env python3
"""Reusable conservative AABB clearance audit for procedural architectural pieces.

Input JSON: {"decorations":[{"id":"...","bounds":[xmin,ymin,zmin,xmax,ymax,zmax],
"group":"...", "connects_to":["id"], "clearance":0}],
"doorways":[{"id":"...","bounds":[...]}]}.
Coordinates are world metres. Intentional connections must be declared on either piece.
The tool reports candidates; meshes and screenshots are needed to confirm visual defects.
"""
import argparse
import json
import math
from pathlib import Path


def validate(data, epsilon=0.001):
    objects = data.get('decorations', [])
    doors = data.get('doorways', [])
    issues = []
    ids = set()
    for obj in objects + doors:
        name = obj.get('id')
        b = obj.get('bounds')
        if not isinstance(name, str) or not name or name in ids:
            raise ValueError('Every object requires a unique nonempty id')
        ids.add(name)
        if not isinstance(b, list) or len(b) != 6 or any(not isinstance(v, (int, float)) or not math.isfinite(v) for v in b) or any(b[i] >= b[i+3] for i in range(3)):
            raise ValueError(f'Invalid bounds for {name}')
        if obj.get('clearance', 0) < 0:
            raise ValueError(f'Negative clearance for {name}')
    def penetration(a, b, padding=0):
        return [min(a[i+3]+padding, b[i+3]) - max(a[i]-padding, b[i]) for i in range(3)]
    for i, a in enumerate(objects):
        for b in objects[i+1:]:
            if b['id'] in a.get('connects_to', []) or a['id'] in b.get('connects_to', []):
                continue
            pad = max(a.get('clearance', 0), b.get('clearance', 0))
            depths = penetration(a['bounds'], b['bounds'], pad)
            if min(depths) > epsilon:
                issues.append({'kind':'decoration_intersection','a':a['id'],'b':b['id'],'overlap_xyz': [round(v, 4) for v in depths]})
        for door in doors:
            depths = penetration(a['bounds'], door['bounds'], a.get('clearance', 0))
            if min(depths) > epsilon:
                issues.append({'kind':'doorway_obstruction','a':a['id'],'b':door['id'],'overlap_xyz':[round(v, 4) for v in depths]})
    return {'status':'CANDIDATE_AABB_AUDIT_NOT_VISUAL_PROOF','decoration_count':len(objects),'doorway_count':len(doors),'candidate_count':len(issues),'candidates':issues,'limitations':'Axis-aligned bounds only. Intended structural contacts must be explicitly declared. Does not validate mesh triangles or camera visibility.'}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('input', type=Path)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    report = validate(json.loads(args.input.read_text(encoding='utf-8')))
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps(report, indent=2))
    return 1 if report['candidate_count'] else 0

if __name__ == '__main__':
    raise SystemExit(main())
