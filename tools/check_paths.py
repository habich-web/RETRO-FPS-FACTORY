#!/usr/bin/env python3
"""Non-destructive structural and referenced-path checks. No Windows runtime claim."""
from pathlib import Path
import re,sys
project=Path(__file__).resolve().parent.parent
root=project.parent
errors=[]; warnings=[]; passed=[]
def check(ok,msg):
 (passed if ok else errors).append(msg)
check((root/'START_HERE.bat').is_file(),'root entry point exists')
check(sorted(x.name for x in root.iterdir())==['START_HERE.bat','project'],'root contains only START_HERE.bat and project/')
for rel in ['CMakeLists.txt','BUILD_ONLY.bat','LAUNCH_SECTOR_GAME.bat','GENERATE_NEW_GAME.bat','tools/build_msvc_cmd.bat','engine/src/sector_demo.cpp','engine/src/sector_world.cpp','tests/sector_game_tests.cpp','docs/README.md']:
 check((project/rel).is_file(),'required path: '+rel)
menu=(root/'START_HERE.bat').read_text(errors='replace')
for target in ['BUILD_ONLY.bat','LAUNCH_SECTOR_GAME.bat','GENERATE_NEW_GAME.bat','dist\\generated_games','docs','logs\\build_log.txt','tools\\check_paths.py']:
 check(target.replace('\\','\\') in menu,'menu reference: '+target)
for filename in ['BUILD_ONLY.bat','LAUNCH_SECTOR_GAME.bat','GENERATE_NEW_GAME.bat']:
 data=(project/filename).read_text(errors='replace')
 check('%~dp0' in data,'location-independent startup: '+filename)
cmake=(project/'CMakeLists.txt').read_text(errors='replace')
# Check explicit source/header references from target declarations, excluding variables/generator expressions.
for m in re.finditer(r'(?<![\w/])((?:engine|tests|generator|tools)/[\w./+-]+\.(?:cpp|c|hpp|h|py))',cmake):
 rel=m.group(1)
 check((project/rel).is_file(),'CMake source: '+rel)
for f in project.rglob('*.bat'):
 if 'tools/cache' in f.as_posix(): continue
 content=f.read_text(errors='replace')
 if re.search(r'(?i)[A-Z]:\\(?:Users|Python|Temp)',content): warnings.append('possible machine-specific path in '+str(f.relative_to(project)))
print('RETRO FPS FACTORY v0.13.3 - PATH INTEGRITY')
print('PASS:',len(passed),'FAIL:',len(errors),'WARN:',len(warnings))
for x in errors: print('FAIL:',x)
for x in warnings[:30]: print('WARN:',x)
print('NOTE: This checks source layout and references; it does not compile or run Windows programs.')
sys.exit(1 if errors else 0)
