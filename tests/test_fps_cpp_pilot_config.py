import os
import unittest
from unittest.mock import patch
from tools import fps_cpp_agent_pilot as pilot


class PilotConfiguration(unittest.TestCase):
    @patch.object(pilot, "gh")
    def test_missing_key_never_claims_an_issue(self, gh):
        for event in ("schedule", "pull_request", "workflow_dispatch"):
            with self.subTest(event=event), patch.dict(os.environ, {
                "GITHUB_REPOSITORY": "owner/repo", "GITHUB_EVENT_NAME": event,
                "GITHUB_OUTPUT": "unused", "GEMINI_API_KEY": "  "
            }, clear=True), patch("builtins.open") as output:
                if event == "workflow_dispatch":
                    with self.assertRaisesRegex(ValueError, "no issue selected"):
                        pilot.main()
                else:
                    with patch("builtins.print") as log:
                        pilot.main()
                        self.assertIn("coding skipped", log.call_args.args[0])
                gh.assert_not_called()
                output.assert_not_called()

    @patch.object(pilot, "gh", return_value="[]")
    def test_configured_runner_still_checks_queue(self, gh):
        with patch.dict(os.environ, {
            "GITHUB_REPOSITORY": "owner/repo", "GEMINI_API_KEY": "test-only"
        }, clear=True):
            pilot.main()
            self.assertEqual(gh.call_count, 2)
