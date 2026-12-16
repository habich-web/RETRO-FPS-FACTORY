"""Exercise the production atlas without a GL context (run in a C++ build shell)."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'engine/src/sector_demo.cpp').read_text()
start = source.index('std::vector<unsigned char> cathedralSurface(bool metal)')
end = source.index('// v2.59.220: floor is a full material system', start)
probe = r'''
#include "procedural_sprite.hpp"
#include <cassert>
#include <set>
uint32_t artSeed=0;
''' + source[start:end] + r'''
int main(){
 for(uint32_t seed: {0u, 1u, 18484u, 0xffffffffu}){
  artSeed=seed;
  const auto stone=cathedralSurface(false), metal=cathedralSurface(true);
  assert(stone==cathedralSurface(false));
  assert(stone!=metal && stone.size()==128*128*4);
  for(size_t i=3;i<stone.size();i+=4)assert(stone[i]==255 && metal[i]==255);
  double mortar=0, face=0, upper=0, lower=0;
  int joints=0, faces=0;
  std::set<int> blockTints;
  for(int y=0;y<128;++y)for(int x=0;x<128;++x){
   const int tx=(x+((y/16)&1)*16)%32, ty=y%16;
   const int value=stone[(y*128+x)*4];
   if(tx<2 || ty<2){mortar+=value;++joints;}
   if(tx>5 && tx<27 && ty>4 && ty<12){face+=value;++faces;}
   if(tx==16 && ty==8)blockTints.insert(value);
   if(tx>4 && tx<28 && ty==2)upper+=value;
   if(tx>4 && tx<28 && ty==14)lower+=value;
  }
  assert(face/faces>mortar/joints+35); // Recessed mortar stays legible.
  assert(upper>lower*1.15); // Consistent light direction across courses.
  assert(blockTints.size()>12); // Broad slab variation, not just pixel grain.
  artSeed=seed^0x12345678u;
  assert(stone!=cathedralSurface(false));
 }
}
'''
compiler = shutil.which('cl') or shutil.which('clang++') or shutil.which('g++')
if not compiler:
    raise RuntimeError('Run in a native C++ build shell')
with tempfile.TemporaryDirectory(prefix='rff-masonry-') as folder:
    folder = Path(folder)
    cpp, exe = folder/'probe.cpp', folder/('probe.exe' if os.name == 'nt' else 'probe')
    cpp.write_text(probe)
    include = ROOT/'engine/include'
    if Path(compiler).stem.lower() == 'cl':
        args = ['/nologo', '/std:c++20', '/EHsc', str(cpp), f'/Fe:{exe}', f'/I{include}']
    else:
        args = ['-std=c++20', str(cpp), '-o', str(exe), f'-I{include}']
    subprocess.run([compiler]+args, cwd=folder, check=True, timeout=60)
    subprocess.run([str(exe)], check=True, timeout=10)
print('PASS opaque, seeded masonry variation and directional joint depth')
