"""Expose the canonical FPS summary suite to the existing Windows tool test gate."""
import importlib.util
from pathlib import Path


def load_tests(loader, standard_tests, pattern):
    # Windows CI already discovers tools/test_agent*.py. Reuse the canonical
    # tests without duplicating assertions or changing workflow permissions.
    source = Path(__file__).resolve().parents[1] / 'tests' / 'test_fps_summary.py'
    spec = importlib.util.spec_from_file_location('_fps_summary_ci_contract', source)
    if spec is None or spec.loader is None:
        raise RuntimeError('FPS summary regression suite is unavailable')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    suite = loader.loadTestsFromModule(module)
    if suite.countTestCases() == 0:
        raise RuntimeError('FPS summary regression suite is empty')
    return suite
