"""Non-visual preflight checks. This cannot establish in-game image quality."""
from pathlib import Path
import ast, sys, zipfile
root=Path(__file__).resolve().parents[1]
checks={
 'launcher': root/'START_HERE.bat',
 'build': root/'tools/commands/BUILD_ONLY.bat',
 'launch': root/'LAUNCH_GAME.bat',
 'renderer': root/'engine/src/renderer.cpp',
 'sector geometry': root/'engine/src/sector_demo.cpp',
 'roadmap': root/'docs/FUTURE_ROADMAP_ORIGINAL_IP_AND_ENEMY_ROSTER_2026-10-24.md',
}
for name,path in checks.items():
 assert path.is_file() and path.stat().st_size>0, f'Missing {name}: {path}'
 print('PASS:',name)
r=(root/'engine/src/renderer.cpp').read_text(encoding='utf-8')
for name,needle in [('arcade','drawMonumentalArcade'),('inner arch','kInnerSegments=16'),('arch transition','v1.25: articulated impost transition')]:
 assert needle in r, f'Missing architectural feature: {name}'
 print('PASS:',name)
for path in sorted((root/'tests').glob('test_v12*.py')):
 if path.name == Path(__file__).name: continue
 ast.parse(path.read_text(encoding='utf-8'),filename=str(path))
 print('PASS: syntax',path.name)
print('PASS: source preflight; Windows rendering NOT verified')
