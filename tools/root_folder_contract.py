#!/usr/bin/env python3
"""Release-blocking root-folder contract; never deletes user files."""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parents[1]
ALLOWED_FILES = frozenset({'START_HERE.bat', 'LAUNCH_GAME.bat', 'CMakeLists.txt', 'CAPTURE_AND_SEND.bat', 'VERSION'})
ALLOWED_DIRS = frozenset({'assets', 'config', 'docs', 'engine', 'games', 'generator', 'logs', 'reports', 'tests', 'tools', 'dist', '.engine_state'})
# Untracked root entries are reported, not deleted. CMakeLists and LAUNCH_GAME
# remain because real build and launcher paths depend on them.
def inspect(root=ROOT):
    return sorted(p.name for p in root.iterdir() if (p.name not in (ALLOWED_DIRS if p.is_dir() and not p.is_symlink() else ALLOWED_FILES)))
def main():
    unexpected=inspect()
    if unexpected:
        print('FAIL root folder contract: unexpected entries: '+', '.join(unexpected))
        print('Nothing was removed. Move or explicitly approve these entries before release.')
        return 1
    for name in sorted(ALLOWED_FILES):
        if not (ROOT/name).is_file():
            print('FAIL missing required root file: '+name)
            return 1
    print('PASS root folder contract: approved root files and folders only')
    return 0
if __name__=='__main__':sys.exit(main())
