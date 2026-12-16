import importlib.util
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]

class GeneratorPackageIntegrity(unittest.TestCase):
    def test_required_blueprint_module(self):
        path = ROOT / "generator" / "building_blueprint.py"
        self.assertTrue(path.is_file())
        spec = importlib.util.spec_from_file_location("building_blueprint", path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        for name in ("apply_blueprint", "apply_service_annex", "apply_monumental_landmarks", "apply_grand_naves"):
            self.assertTrue(callable(getattr(module, name, None)), name)

    def test_real_generator_smoke(self):
        with tempfile.TemporaryDirectory() as tmp:
            result = subprocess.run([sys.executable, str(ROOT / "generator" / "build_game.py"), "--out", tmp, "--seed", "18484"], capture_output=True, text=True, timeout=120)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertTrue(any(path.name == "manifest.json" for path in pathlib.Path(tmp).rglob("manifest.json")))
