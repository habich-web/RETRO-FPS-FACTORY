"""Executable gate contracts and fail-closed infrastructure regression tests."""
from pathlib import Path
import sys
import subprocess
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
import architecture_behavior_checks as checks

class IntegrityBehavior(unittest.TestCase):
    def test_current_production_behavior(self):
        results, errors = checks.audit()
        self.assertEqual(set(results), set(checks.CASES+checks.NATIVE))
        self.assertTrue(all(results.values()), errors)

    def test_missing_source_fails_closed(self):
        import tempfile
        with tempfile.TemporaryDirectory() as root:
            results, errors = checks.audit(root)
        self.assertFalse(any(results.values()))
        self.assertEqual(set(results), set(errors))

    def test_native_compile_failure_fails_closed(self):
        with patch.object(checks, 'native_probe', side_effect=subprocess.CalledProcessError(2, 'compiler', stderr='bad source')):
            results, errors = checks.audit()
        for name in checks.NATIVE:
            self.assertFalse(results[name])
            self.assertIn('bad source', errors[name])

    def test_native_runtime_failure_is_error(self):
        with patch.object(checks, 'compiler_command', return_value=['compiler']), patch.object(
                checks.subprocess, 'run', side_effect=[None, subprocess.CalledProcessError(1, 'probe')]):
            with self.assertRaises(subprocess.CalledProcessError):
                checks.native_probe(checks.ROOT, checks.NATIVE[0])

    def test_native_timeout_is_error(self):
        with patch.object(checks, 'compiler_command', return_value=['compiler']), patch.object(
                checks.subprocess, 'run', side_effect=subprocess.TimeoutExpired('compiler', 60)):
            with self.assertRaises(subprocess.TimeoutExpired):
                checks.native_probe(checks.ROOT, checks.NATIVE[0])

    def test_missing_compiler_is_error(self):
        with patch.dict('os.environ', {}, clear=True), patch.object(checks.shutil, 'which', return_value=None):
            with self.assertRaises(RuntimeError):
                checks.compiler_command()

if __name__ == '__main__':
    unittest.main()
