"""Prepare a versioned, toolchain-scoped SDL3 install shared across extracted releases.
No cache is trusted unless SDL3Config.cmake, SDL3.dll and SDL3.lib exist.
"""
import argparse, hashlib, json, os, pathlib, subprocess, sys, time
VERSION='3.2.28'
URL='https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.2.28.tar.gz'
BOOTSTRAP='cmake_minimum_required(VERSION 3.21)\nproject(RFFSharedSDL3 LANGUAGES C CXX)\ninclude(FetchContent)\nset(SDL_TESTS OFF CACHE BOOL "" FORCE)\nset(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)\nset(SDL_INSTALL ON CACHE BOOL "" FORCE)\nFetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.2.28.tar.gz DOWNLOAD_EXTRACT_TIMESTAMP TRUE)\nFetchContent_MakeAvailable(SDL3)\n'
def run(args):
 print('SHARED SDL3:', ' '.join(map(str,args)),flush=True)
 return subprocess.run(args,check=False).returncode
def valid(prefix):
 return (prefix/'bin'/'SDL3.dll').is_file() and (prefix/'lib'/'SDL3.lib').is_file() and any(prefix.rglob('SDL3Config.cmake'))
def main():
 a=argparse.ArgumentParser();a.add_argument('--cmake',required=True);a.add_argument('--generator',required=True);a.add_argument('--make-program',required=True);a.add_argument('--toolchain',required=True);a.add_argument('--output',required=True);a.add_argument('--root',required=True);args=a.parse_args()
 key=hashlib.sha256(json.dumps({'version':VERSION,'toolchain':args.toolchain.lower(),'generator':args.generator,'make_program':args.make_program.lower()},sort_keys=True).encode()).hexdigest()[:20]
 root=pathlib.Path(args.root).resolve()/'sdl3'/('sdl-'+VERSION+'-'+key)
 prefix=root/'install';build=root/'build';project=root/'bootstrap';marker=prefix/'.rff_verified.json'
 output=pathlib.Path(args.output);output.parent.mkdir(parents=True,exist_ok=True)
 if valid(prefix) and marker.is_file():
  try:
   meta=json.loads(marker.read_text());assert meta['key']==key
   output.write_text(str(prefix));print('SHARED SDL3 CACHE HIT:',prefix);return 0
  except (ValueError,KeyError,AssertionError):pass
 project.mkdir(parents=True,exist_ok=True);(project/'CMakeLists.txt').write_text(BOOTSTRAP)
 start=time.perf_counter()
 config=[args.cmake,'-S',str(project),'-B',str(build),'-G',args.generator,'-DCMAKE_MAKE_PROGRAM='+args.make_program,'-DCMAKE_BUILD_TYPE=Release','-DCMAKE_INSTALL_PREFIX='+str(prefix),'-DSDL_TESTS=OFF','-DSDL_EXAMPLES=OFF','-DSDL_INSTALL=ON']
 if run(config):return 21
 if run([args.cmake,'--build',str(build),'--config','Release','--target','SDL3-shared','SDL3_test','--parallel']):return 22
 # SDL3's install rules require SDL3_test.lib even with SDL_TESTS=OFF.
 # Build the library explicitly; do not enable SDL's full test suite.
 if run([args.cmake,'--install',str(build),'--config','Release','--prefix',str(prefix)]):return 23
 if not valid(prefix):
  missing=[str(p) for p in [prefix/'bin'/'SDL3.dll',prefix/'lib'/'SDL3.lib'] if not p.is_file()]
  if not any(prefix.rglob('SDL3Config.cmake')):missing.append('SDL3Config.cmake')
  print('ERROR: incomplete SDL3 SDK; refusing cache; missing:',', '.join(missing));return 24
 marker.write_text(json.dumps({'key':key,'version':VERSION,'seconds':round(time.perf_counter()-start,2),'toolchain':args.toolchain},indent=2))
 output.write_text(str(prefix));print('SHARED SDL3 READY:',prefix);return 0
if __name__=='__main__':sys.exit(main())
