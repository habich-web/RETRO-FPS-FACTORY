"""Compile production cathedral code against a recording GL sink (no SDL/GPU).

Extraction selects executable blocks, never asserts their spelling or call count.
Compiler errors, missing blocks and failed geometry checks are hard failures.
Set CXX to a C++20 compiler command (e.g. 'zig c++' or 'clang++').
"""
from pathlib import Path
import hashlib
import os
import shlex
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def compiler_environment():
    """Use the native Windows toolchain from ordinary FAST_DEV shells too."""
    if os.environ.get('CXX'):
        return shlex.split(os.environ['CXX']), os.environ.copy()
    for name in ('clang++', 'g++', 'cl'):
        if shutil.which(name):
            return [name], os.environ.copy()
    if os.name == 'nt':
        vswhere = Path(os.environ.get('ProgramFiles(x86)', 'C:/Program Files (x86)')) / 'Microsoft Visual Studio/Installer/vswhere.exe'
        if vswhere.is_file():
            installation = subprocess.run(
                [str(vswhere), '-latest', '-products', '*', '-requires',
                 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'],
                check=True, capture_output=True, text=True, timeout=15).stdout.strip()
            setup = Path(installation) / 'VC/Auxiliary/Build/vcvars64.bat'
            if installation and setup.is_file():
                result = subprocess.run(
                    f'cmd.exe /d /s /c "call "{setup}" >nul && set"',
                    check=True, capture_output=True, text=True, timeout=30)
                environment = dict(line.split('=', 1) for line in result.stdout.splitlines()
                                   if '=' in line and not line.startswith('='))
                compiler = shutil.which('cl.exe', path=environment.get('Path', environment.get('PATH', '')))
                if compiler:
                    return [compiler], environment
    raise RuntimeError('Cathedral behavior tests require a C++20 compiler; set CXX or install MSVC C++ build tools')


def checked_run(command, **kwargs):
    try:
        return subprocess.run(command, check=True, capture_output=True, text=True, **kwargs)
    except subprocess.CalledProcessError as error:
        # FAST_DEV captures stderr; preserve the actual assertion/compiler diagnostic.
        import sys
        print(error.stdout + error.stderr, file=sys.stderr)
        raise


def section(text, start, end):
    return text[text.index(start):text.index(end, text.index(start))]


def run(case):
    sector = (ROOT/'engine/src/sector_demo.cpp').read_text()
    renderer = (ROOT/'engine/src/renderer.cpp').read_text()
    owners = section(sector, '// The cathedral canopy replaces (not overlays) the old flat ceiling.', 'sector::V roomFacingNormal(')
    mesh = section(sector, '   const double cx=(minX+maxX)*.5,cy=(minY+maxY)*.5;', '   // v2.70: keep the cathedral masonry atlas active')
    molding = section(renderer, '   const bool roofEdgeEligible=', '   // v2.59.47: recessed shadow joint')
    tall = section(sector, ' if(!r.outdoor && (r.kind==72 || r.kind==73) && r.ceil-r.floor>=8.0){', '   const sector::V edge=wall.b-wall.a;')
    legacy_start = sector.index(' // v0.73: monumental cathedral pointed arches')
    legacy = section(sector[legacy_start:], ' if(!r.outdoor && (r.kind==72 || r.kind==73) &&', '   sector::V edge=wall.b-wall.a;')
    springline = section(sector, '   // Instead, follow the springline along all four edges', '   // v2.59.208:')
    threshold_scope = sector[sector.index('    // v2.99: Recessed cross-joints'):]
    threshold = section(threshold_scope, '    if(blockCount>1){', '    // v2.299: Restore every mutated state')
    wall_lighting = section(sector, 'struct RoomLight {', '// v2.59.97: record WHO')
    wall_grid = section(sector, ' // WALL_STATIC_MESH_BEGIN', ' probeWallColor=oldProbeWall;')
    source = (ROOT/'tests/cathedral_fast_dev_probe.cpp').read_text()
    source = source.replace('// WALL_LIGHTING', wall_lighting).replace('// WALL_GRID', wall_grid)
    source = source.replace('// SPRINGLINE_BATCH', springline).replace('// THRESHOLD_BATCH', threshold)
    source = source.replace('// TALL', tall).replace('// LEGACY', legacy)
    source = source.replace('// OWNERS', owners).replace('// MESH', mesh).replace('// MOLDING', molding)
    compiler, environment = compiler_environment()
    digest = hashlib.sha256((source + repr(compiler)).encode())
    for name in ('engine/src/cathedral_geometry.hpp', 'engine/src/cathedral_lighting.hpp', 'engine/include/sector_world.hpp', 'engine/include/architectural_visibility.hpp'):
        digest.update((ROOT/name).read_bytes())
    cache = Path(tempfile.gettempdir())/'rff-cathedral-fast-dev-v2'/digest.hexdigest()
    cache.mkdir(parents=True, exist_ok=True)
    exe = cache/('probe.exe' if os.name == 'nt' else 'probe')
    if not exe.exists():
        # Publish only a successfully compiled executable, never a partial file.
        with tempfile.TemporaryDirectory(dir=cache) as folder:
            work = Path(folder)
            cpp = work/'probe.cpp'
            candidate = work/exe.name
            cpp.write_text(source)
            includes = [ROOT/'engine/src', ROOT/'engine/include']
            if Path(compiler[0]).stem.lower() == 'cl':
                args = ['/nologo', '/std:c++20', '/EHsc', str(cpp), f'/Fe:{candidate}'] + [f'/I{p}' for p in includes]
            else:
                args = ['-std=c++20', '-O0', str(cpp), '-o', str(candidate)] + [f'-I{p}' for p in includes]
            # The extracted cathedral probe is a large C++ translation unit; allow slower hosted Windows runners to finish.
            checked_run(compiler+args, cwd=work, env=environment, timeout=120)
            candidate.replace(exe)
    checked_run([str(exe), case], timeout=10)
