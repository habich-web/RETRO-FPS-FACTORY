"""Execute production Art initialization with recording texture allocators."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT/'engine/src/sector_demo.cpp').read_text()
art = source[source.index('struct Art {'):source.index('// Architectural material atlas')]
init = source[source.index('Art createArt()'):source.index('void billboard(')]
owners = source[source.index('int stencilOwnerForPass('):source.index('void setStencilOwner(')]
# Distinct handles expose atlas/sprite swaps and missing or duplicate slots.
slots = 'wall floor ceiling enemy health ammo weapon heavy runner weapon2 wallAlt floorAlt ceilingAlt barrel key switchPanel cache prop enemyBack enemySide enemyWalk enemyAttack ornament spire crystal arch'.split()
checks = '\n'.join(f'if(a.{name}!={100+i})return {i+1};' for i,name in enumerate(slots))
cpp = r'''
#include <filesystem>
#include <string>
#include <cstring>
using GLuint=unsigned;
std::string packageDir;
unsigned allocated=0,deleted=0;
GLuint texture(int style){++allocated;return 100+style;}
GLuint cathedralTexture(bool metal){++allocated;return metal?201:200;}
GLuint cathedralFloorTexture(bool alternate){++allocated;return alternate?203:202;}
GLuint loadPPM(const std::string&){return packageDir.empty()?0:300;}
void glDeleteTextures(int n,const GLuint*){deleted+=n;}
''' + art + init + owners + '\nint main(){auto a=createArt();\n' + checks + r'''
 if(a.basalt!=200||a.metal!=201||a.cathedralFloor!=202||a.cathedralFloorAlt!=203)return 40;
 if(allocated!=30||deleted!=0)return 41;
 packageDir="fixture";a=createArt();
 if(a.wall!=300||a.floor!=300||a.ceiling!=300||a.runner!=108||a.arch!=125)return 42;
 if(allocated!=60||deleted!=3)return 43;
 if(stencilOwnerForPass("door_leaf")!=8||stencilOwnerForPass("actor_sprite")!=7||stencilOwnerForPass("wall_or_portal")!=3||
    stencilOwnerForPass("architectural_decoration")!=4||stencilOwnerForPass("vault_roof_geometry")!=5)return 44;
}
'''
compiler = shutil.which('cl') or shutil.which('g++') or shutil.which('clang++')
if not compiler:
    raise RuntimeError('Run from a C++20 native build environment')
with tempfile.TemporaryDirectory(prefix='rff-art-slots-') as directory:
    path=Path(directory); file=path/'probe.cpp'; file.write_text(cpp)
    exe=path/('probe.exe' if os.name=='nt' else 'probe')
    args=([compiler,'/nologo','/std:c++20','/EHsc',str(file),f'/Fe:{exe}']
          if Path(compiler).stem.lower()=='cl' else
          [compiler,'-std=c++20',str(file),'-o',str(exe)])
    subprocess.run(args,cwd=path,check=True,timeout=45)
    subprocess.run([str(exe)],check=True,timeout=10)
print('PASS: all 30 Art slots, allocation ownership, package replacement')
