#!/usr/bin/env python3
"""Validate sprite sheets at the exact location the game executable uses."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from build_game import verify_sprite_assets
if __name__=='__main__':
    exe=Path(sys.argv[1]).resolve()
    if not exe.is_file():
        raise SystemExit(f'ERROR: Game executable missing: {exe}')
    directory=exe.parent/'assets'/'generated'
    try:
        verify_sprite_assets(directory)
    except (OSError,RuntimeError) as exc:
        raise SystemExit(f'ERROR: Game artwork missing or corrupt: {exc}')
    print('GAME ASSETS VERIFIED: both sprite sheets available next to executable')
