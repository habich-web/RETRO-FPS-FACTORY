"""Keep verbose cathedral seam diagnostics opt-in in ordinary gameplay."""
from pathlib import Path
import unittest


class PortalAuditOptInTests(unittest.TestCase):
    def test_remaining_high_volume_audit_records_are_gated(self):
        source = (Path(__file__).resolve().parents[1] /
                  "engine" / "src" / "sector_demo.cpp").read_text(encoding="utf-8")
        markers = (
            "PORTAL_ROOF_COVERAGE:",
            "MIXED_ROOF_UPPER_WALL:",
            "VAULT_UNPAIRED_EDGE:",
            "VAULT_BOUNDARY_AUDIT:",
            "SHARED_VAULT_JOINTS:",
            "ADAPTIVE_VAULT_SEAMS:",
        )
        for marker in markers:
            with self.subTest(marker=marker):
                index = source.index(marker)
                prefix = source[max(0, index - 260):index]
                self.assertIn("verbosePortalAudit()", prefix,
                              f"{marker} must be behind the explicit audit opt-in")

    def test_audit_switch_is_explicit_and_off_by_default(self):
        source = (Path(__file__).resolve().parents[1] /
                  "engine" / "src" / "sector_demo.cpp").read_text(encoding="utf-8")
        start = source.index("bool verbosePortalAudit()")
        end = source.index("\n}", start)
        function = source[start:end]
        self.assertIn('std::getenv("RETRO_FPS_PORTAL_AUDIT")', function)
        self.assertIn('std::strcmp(v,"1")==0', function)


if __name__ == "__main__":
    unittest.main()
