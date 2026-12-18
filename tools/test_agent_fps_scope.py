import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.fps_gemini_agent_pilot import scoped_target

class ScopeTests(unittest.TestCase):
    def test_allowed(self):
        self.assertEqual(scoped_target({"title":"Fix lighting","body":"Agent allowed file: engine/src/cathedral_lighting.hpp"}), "engine/src/cathedral_lighting.hpp")
    def test_readme(self):
        self.assertEqual(scoped_target({"title":"README wording","body":""}), "README.md")
    def test_rejected(self):
        for body in ["Agent allowed file: .github/workflows/windows.yml", "Agent allowed file: ../secret", "Agent allowed file: generator/geometry_validation.py\nAgent allowed file: engine/src/cathedral_lighting.hpp", ""]:
            with self.subTest(body=body), self.assertRaises(ValueError):
                scoped_target({"title":"Fix code","body":body})
    def test_workflow_selector_compiles(self):
        import textwrap
        workflow = (Path(__file__).resolve().parents[1] / ".github/workflows/fps-gemini-agent-pilot.yml").read_text()
        self.assertEqual(workflow.count("run: python3 tools/fps_gemini_agent_pilot.py"), 1)
        selector = workflow.split("python3 - <<'PY'\n", 1)[1].split("\n          PY", 1)[0]
        compile(textwrap.dedent(selector), "<workflow selector>", "exec")
if __name__ == "__main__":
    unittest.main()
