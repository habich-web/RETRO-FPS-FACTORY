"""Analyze an existing build log; does not modify or compile the game."""
import pathlib, re, sys
path=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else pathlib.Path('logs/build_log.txt')
if not path.exists(): raise SystemExit('Build log not found: '+str(path))
s=path.read_text(errors='replace')
errors=[x.strip() for x in s.splitlines() if re.search(r'error C\d+|fatal error|FAILED:',x)]
print('Compiler diagnostics:',len(errors))
for line in errors[:24]:print(line[-260:])
if "too many initializers" in s:print('ACTION: inspect Art initializer/field count in sector_demo.cpp')
if "enemyWalk" in s or "enemyAttack" in s:print('ACTION: ensure animated sprite texture members exist in Art')
if "billboard" in s and "does not take" in s:print('ACTION: pass position,bottom,height,width,yaw,texture to billboard')
versions=sorted(set(re.findall(r'RETRO_FPS_FACTORY_v0_\d+_\d+',s)))
if versions:print('Source directories mentioned:',', '.join(versions))
