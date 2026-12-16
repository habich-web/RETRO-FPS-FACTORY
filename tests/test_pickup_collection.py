"""Compile and execute the real pickup regression test in unittest discovery."""
from pathlib import Path
import tempfile
import unittest
from cathedral_behavior import compiler_environment, checked_run

ROOT = Path(__file__).resolve().parents[1]

class PickupCollectionTests(unittest.TestCase):
    def test_blocked_pickups_and_unlocks(self):
        compiler, environment = compiler_environment()
        with tempfile.TemporaryDirectory() as tmp:
            is_msvc = Path(compiler[0]).stem.lower() == 'cl'
            exe = Path(tmp) / ('pickup_collection_tests.exe' if is_msvc else 'pickup_collection_tests')
            src = ROOT / 'engine/src'
            include = ROOT / 'engine/include'
            sources = [ROOT / 'tests/pickup_collection_tests.cpp', src / 'combat.cpp', src / 'world.cpp']
            if is_msvc:
                args = ['/nologo', '/std:c++20', '/EHsc', '/UNDEBUG', '/I' + str(src), '/I' + str(include)] + list(map(str, sources)) + ['/Fe:' + str(exe)]
            else:
                args = ['-std=c++20', '-UNDEBUG', '-I' + str(src), '-I' + str(include)] + list(map(str, sources)) + ['-o', str(exe)]
            checked_run(compiler + args, env=environment, timeout=90)
            checked_run([str(exe)], env=environment, timeout=15)
