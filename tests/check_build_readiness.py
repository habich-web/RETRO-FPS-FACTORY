from pathlib import Path
import shutil, subprocess, sys
root=Path(__file__).resolve().parents[1]
cxx=shutil.which('g++') or shutil.which('clang++')
if not cxx:
 print('BLOCKED: C++ compiler unavailable');sys.exit(2)
for name in ('test_v093_unified_bays.cpp','test_v094_architecture.cpp'):
 source=root/'tests'/name
 result=subprocess.run([cxx,'-std=c++20','-Wall','-Wextra','-Werror','-fsyntax-only',str(source)],capture_output=True,text=True)
 print(name, 'PASS' if result.returncode==0 else 'FAIL')
 if result.returncode:print(result.stderr);sys.exit(1)
# SDL3 headers are required for the game; check rather than pretending full compilation passed.
probe=subprocess.run([cxx,'-std=c++20','-fsyntax-only','-x','c++','-'],input='#include <SDL3/SDL.h>\n',capture_output=True,text=True)
if probe.returncode:
 print('BLOCKED: full game syntax check requires SDL3 development headers');sys.exit(0)
result=subprocess.run([cxx,'-std=c++20','-fsyntax-only','-I'+str(root/'engine/include'),'-I'+str(root/'engine/src'),str(root/'engine/src/sector_demo.cpp')],capture_output=True,text=True)
print('Full sector_demo syntax:', 'PASS' if result.returncode==0 else 'FAIL')
if result.returncode:print(result.stderr);sys.exit(1)
