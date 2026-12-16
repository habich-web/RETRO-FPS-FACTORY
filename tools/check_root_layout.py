"""Check that generated files and historical release notes are not in project root."""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parents[1]
ALLOWED = {"CMakeLists.txt", "START_HERE.bat", "LAUNCH_GAME.bat", "VERSION"}
IGNORE = {".git", ".gitignore", ".gitattributes"}
violations = []
for p in ROOT.iterdir():
    if not p.is_file() or p.name in ALLOWED or p.name in IGNORE:
        continue
    violations.append(p.name)
if violations:
    print("ROOT LAYOUT WARNING: unexpected files in project root:")
    for name in sorted(violations):
        print(" -", name)
    print("Preserve user files; do not delete them automatically.")
    sys.exit(1)
print("PASS: root folder contains only approved files.")
