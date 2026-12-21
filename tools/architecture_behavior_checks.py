"""Execute production geometry and visibility probes; no GPU or visual claims.

Missing compilers, extraction errors, compilation errors and assertion failures
are failures, never skipped checks. CXX selects the native C++20 compiler.
"""
from pathlib import Path
import importlib.util
import os
import shlex
import shutil
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
CASES = ('mesh', 'profile', 'molding', 'ownership', 'supports')
NATIVE = ('architectural_visibility_tests', 'cathedral_structural_continuity_tests')


def compiler_command():
    if os.environ.get('CXX'):
        return shlex.split(os.environ['CXX'])
    for name in ('clang++', 'g++', 'cl'):
        if shutil.which(name):
            return [name]
    raise RuntimeError('Architecture checks require a C++20 compiler; set CXX or use the native build environment')


def native_probe(root, name):
    compiler = compiler_command()
    directory = tempfile.mkdtemp(prefix='rff-integrity-')
    try:
        exe = Path(directory)/'probe.exe'
        source = root/'tests'/f'{name}.cpp'
        include = root/'engine/include'
        if Path(compiler[0]).stem.lower() == 'cl':
            args = ['/nologo', '/std:c++20', '/EHsc', '/UNDEBUG', str(source), f'/I{include}', f'/Fe:{exe}']
        else:
            args = ['-std=c++20', '-UNDEBUG', str(source), f'-I{include}', '-o', str(exe)]
        subprocess.run(compiler+args, cwd=directory, check=True, timeout=60, capture_output=True, text=True)
        subprocess.run([str(exe)], check=True, timeout=15, capture_output=True, text=True)
    finally:
        cleanup_probe(directory)


def cleanup_probe(directory):
    for attempt in range(6):
        try:
            shutil.rmtree(directory)
            break
        except PermissionError:
            if attempt == 5:
                print(f'WARNING: temporary probe cleanup deferred: {directory}')
                break
            time.sleep(0.5 * (attempt + 1))


def audit(root=None):
    """Return per-probe results and diagnostics from the supplied source tree."""
    root = Path(root) if root is not None else ROOT
    checks, errors = {}, {}
    try:
        spec = importlib.util.spec_from_file_location('rff_cathedral_behavior', root/'tests/cathedral_behavior.py')
        behavior = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(behavior)
        behavior.ROOT = root
    except Exception as exc:
        behavior = None
        load_error = str(exc)
    for name in CASES + NATIVE:
        try:
            if name in CASES:
                if behavior is None:
                    raise RuntimeError(load_error)
                behavior.run(name)
            else:
                native_probe(root, name)
            checks[name] = True
        except Exception as exc:
            checks[name] = False
            errors[name] = str(exc)
            if isinstance(exc, subprocess.CalledProcessError):
                errors[name] += '\n' + (exc.stdout or '') + (exc.stderr or '')
    return checks, errors
