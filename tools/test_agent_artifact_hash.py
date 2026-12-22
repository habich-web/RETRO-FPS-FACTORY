"""Exercise the actual artifact hash CLI with a synthetic ZIP, without distribution."""
from pathlib import Path
import hashlib
import subprocess
import sys
import tempfile
import unittest
import zipfile


HELPER = Path(__file__).with_name("artifact_hash.py")


class ArtifactHashTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.archive = Path(self.temp.name) / "game bundle.zip"
        self.manifest = Path(self.temp.name) / "game.sha256"
        with zipfile.ZipFile(self.archive, "w") as archive:
            archive.writestr("game.txt", "synthetic release fixture")

    def cli(self, action):
        return subprocess.run(
            [sys.executable, str(HELPER), action, str(self.archive), str(self.manifest)],
            capture_output=True, text=True, check=False,
        )

    def test_archive_roundtrip_matches_independent_sha256(self):
        self.assertEqual(self.cli("write").returncode, 0)
        expected = hashlib.sha256(self.archive.read_bytes()).hexdigest()
        self.assertEqual(self.manifest.read_text(encoding="ascii"), expected + "\n")
        self.assertEqual(self.cli("verify").returncode, 0)

    def test_modified_archive_rejected(self):
        self.assertEqual(self.cli("write").returncode, 0)
        with zipfile.ZipFile(self.archive, "a") as archive:
            archive.writestr("changed.txt", "changed bytes")
        self.assertEqual(self.cli("verify").returncode, 6)

    def test_missing_manifest_rejected(self):
        self.assertEqual(self.cli("verify").returncode, 4)

    def test_malformed_manifest_rejected(self):
        for invalid in (b"", b"0" * 63, b"g" * 64, b"0" * 64 + b"\nextra", b"\xff"):
            with self.subTest(invalid=invalid):
                self.manifest.write_bytes(invalid)
                result = self.cli("verify")
                self.assertEqual(result.returncode, 5)
                self.assertIn("Invalid SHA256 manifest", result.stderr)
                self.assertNotIn("Traceback", result.stderr)

    def test_missing_archive_rejected(self):
        self.archive.unlink()
        for action in ("write", "verify"):
            with self.subTest(action=action):
                self.assertEqual(self.cli(action).returncode, 3)


if __name__ == "__main__":
    unittest.main()
