"""Auditable, bounded planning/memory/quality helpers for the autonomous developer.

No model calls, external access or mutation of project source occurs here.
"""
import json
import re
from pathlib import Path

PRIORITIES = (
    ('regression', ('regression', 'failure', 'test', 'crash', 'broken', 'repair', 'fix')),
    ('performance', ('fps', 'performance', 'frame time', 'opengl', 'submissions', 'culling')),
    ('visual', ('cathedral', 'gothic', 'vault', 'material', 'lighting', 'door', 'sprite')),
    ('gameplay', ('weapon', 'enemy', 'pickup', 'procedural', 'generator')),
)


def task_category(task):
    lower = task.lower()
    for category, words in PRIORITIES:
        if any(word in lower for word in words):
            return category
    return 'general'


def plan_tasks(pending, *, reorder=False):
    """Preserve reviewed roadmap order by default; optional stable priority ordering."""
    if not reorder:
        return list(pending)
    ranking = {'regression': 0, 'performance': 1, 'visual': 2, 'gameplay': 3, 'general': 4}
    return sorted(pending, key=lambda entry: (ranking[task_category(entry[1])], entry[0]))


def read_memory(state, limit=6):
    path = Path(state) / 'verified_memory.jsonl'
    if not path.exists():
        return ''
    try:
        entries = []
        for line in path.read_text(encoding='utf-8').splitlines()[-limit:]:
            item = json.loads(line)
            if isinstance(item, dict) and item.get('task') and item.get('files'):
                entries.append(f"- {str(item['task'])[:150]}: {', '.join(map(str, item['files'][:8]))}")
        return ('Recent verified changes (do not repeat without evidence):\n' + '\n'.join(entries) + '\n') if entries else ''
    except (OSError, ValueError, TypeError):
        return ''


def record_verified(state, task, files, build_seconds, test_seconds):
    path = Path(state) / 'verified_memory.jsonl'
    path.parent.mkdir(parents=True, exist_ok=True)
    item = {'task': task[:300], 'category': task_category(task),
            'files': list(files)[:40], 'build_seconds': build_seconds,
            'test_seconds': test_seconds}
    with path.open('a', encoding='utf-8') as stream:
        stream.write(json.dumps(item, ensure_ascii=False) + '\n')


def detect_metrics(text):
    """Extract metrics only from explicitly labeled benchmark values; no guesses."""
    patterns = {
        'fps': r'(?im)^\s*(?:average\s+)?fps\s*[:=]\s*(\d+(?:\.\d+)?)\b',
        'submissions': r'(?im)^\s*(?:opengl\s+)?submissions(?:\s+per\s+frame)?\s*[:=]\s*(\d+)\b',
        'primitives': r'(?im)^\s*(?:rendered\s+)?primitives(?:\s+per\s+frame)?\s*[:=]\s*(\d+)\b',
    }
    result = {}
    for key, pattern in patterns.items():
        matches = re.findall(pattern, text)
        if matches:
            result[key] = float(matches[-1]) if key == 'fps' else int(matches[-1])
    return result


def compare_metrics(before, after, tolerance=0.05):
    """Conservative: unknown metrics cannot be considered a pass."""
    if 'fps' not in before or 'fps' not in after:
        return 'NOT_VERIFIED'
    if after['fps'] < before['fps'] * (1 - tolerance):
        return 'REGRESSION'
    for key in ('submissions', 'primitives'):
        if key in before and key in after and after[key] > before[key] * (1 + tolerance):
            return 'REGRESSION'
    return 'PASS'
