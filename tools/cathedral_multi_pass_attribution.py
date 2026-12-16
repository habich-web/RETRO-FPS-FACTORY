"""Compare one fixed camera with five independent render-pass omissions.

The result is diagnostic only: occlusion, lighting and depth dependencies mean
pixel changes cannot establish exclusive geometric ownership.
"""
import json
import sys
from pathlib import Path
from cathedral_visual_audit import audit

PASSES = ('solid_walls', 'portals', 'ceiling', 'vault_roof', 'lighting', 'decoration')
CAMERA = 'cathedral_room27_junction'

def analyze(folder):
    folder = Path(folder)
    normal = folder / (CAMERA + '.bmp')
    if not normal.is_file():
        raise FileNotFoundError(normal)
    reference = audit(normal)
    results = []
    for name in PASSES:
        isolated = folder / (CAMERA + '_without_' + name + '.bmp')
        if not isolated.is_file():
            results.append({'pass': name, 'status': 'missing'})
            continue
        current = audit(isolated, normal)
        results.append({
            'pass': name, 'status': 'measured',
            'green_percent_without_pass': current['green_percent'],
            'green_percentage_point_reduction': round(reference['green_percent'] - current['green_percent'], 3),
            'changed_percent': current['changed_percent'],
            'mean_rgb_channel_delta': current['mean_rgb_channel_delta'],
        })
    report = {
        'camera': CAMERA, 'normal_green_percent': reference['green_percent'],
        'normal_cyan_percent': reference['cyan_percent'], 'passes': results,
        'interpretation': 'Ceiling isolates PLANAR ceilings only; cathedral vault roofs are rendered in architecture() and isolated separately as vault_roof. Omission comparisons are not additive and do not establish ownership. A missing capture is not zero contribution.',
    }
    path = folder / 'cathedral_multi_pass_attribution.json'
    path.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('MULTI-PASS ATTRIBUTION:', path)
    return report

if __name__ == '__main__':
    analyze(sys.argv[1])
