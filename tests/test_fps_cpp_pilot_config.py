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

    @patch.object(pilot, "gh")
    def test_overlap_on_later_page_stops_before_selection(self, gh):
        gh.side_effect = ['[{"number":150,"state":"open","head":{"ref":"agent/other"}}]',
                          '[[{"filename":"README.md"}],[{"filename":"engine/src/sector_game.cpp"}]]']
        with patch.dict(os.environ, {"GITHUB_REPOSITORY":"owner/repo",
                                     "GEMINI_API_KEY":"test-only"}, clear=True):
            pilot.main()
            self.assertEqual(gh.call_count, 2)

    @patch.object(pilot, "gh")
    def test_markdown_scope_still_requires_exact_files(self, gh):
        import json
        for extra in ("", ", other.cpp"):
            issue = dict(number=143, state="open", user={"login":"owner"},
                         labels=[{"name":"good first issue"}],
                         body="## Agent allowed files: " + ", ".join(sorted(pilot.ALLOWED)) + extra)
            gh.side_effect = ["[]", json.dumps([issue])]
            with patch.dict(os.environ, {"GITHUB_REPOSITORY":"owner/repo",
                                         "GEMINI_API_KEY":"test-only"}, clear=True), \
                 patch.object(pilot.Path, "read_text", side_effect=RuntimeError("selected")):
                if extra:
                    pilot.main()
                else:
                    with self.assertRaisesRegex(RuntimeError, "selected"):
                        pilot.main()
