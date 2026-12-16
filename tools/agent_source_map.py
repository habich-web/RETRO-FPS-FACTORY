"""Fast, deterministic source navigation hints for the autonomous developer.

Never executes code from the repository or indexes ignored build artifacts.
"""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parent.parent
STOPWORDS = set('the and for with from into that this while using without after before their existing improve fix add test tests source engine game procedural renderer rendering gothic cathedral performance of in to a an on by so is are'.split())
SUFFIXES = {'.cpp', '.c', '.h', '.hpp', '.py', '.bat', '.cmake', '.txt'}

def source_hints(task, root=ROOT, limit=12):
    """Return bounded file paths, ranked by task words, without reading large files."""
    try:
        proc = subprocess.run(['git', 'ls-files', '-z'], cwd=root, capture_output=True, timeout=8, check=True)
        names = [Path(p.decode('utf-8', 'replace')) for p in proc.stdout.split(b'\0') if p]
    except (OSError, subprocess.SubprocessError):
        names = [p.relative_to(root) for base in ('engine', 'tools', 'tests', 'config')
                 if (root / base).exists() for p in (root / base).rglob('*') if p.is_file()]
    words = {w for w in re.findall(r'[a-z0-9_]+', task.lower()) if len(w) > 3 and w not in STOPWORDS}
    ranked = []
    for path in names:
        if path.suffix.lower() not in SUFFIXES or any(s in path.parts for s in ('cache','build','dist','reports','.git')):
            continue
        s = path.as_posix().lower()
        name = path.stem.lower()
        score = sum((5 if w in name else 2) if w in s else 0 for w in words)
        if score:
            ranked.append((-score, s, path.as_posix()))
    ranked.sort()
    return [p for _, _, p in ranked[:limit]]


def prompt_hints(task, root=ROOT):
    paths = source_hints(task, root)
    if not paths:
        return ''
    return ('Potentially relevant tracked files (navigation hints, verify before editing):\n' +
            '\n'.join(' - ' + p for p in paths) + '\n')
