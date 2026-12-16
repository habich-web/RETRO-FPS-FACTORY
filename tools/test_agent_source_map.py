"""Lightweight, offline checks for autonomous source navigation."""
import tempfile
import unittest
from pathlib import Path
from agent_source_map import source_hints, prompt_hints

class SourceMapTests(unittest.TestCase):
    def test_ranked_paths_and_exclusion(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for file in ('engine/src/cathedral_lighting.cpp', 'engine/src/other.cpp',
                         'tools/cache/cathedral_lighting.cpp', 'reports/cathedral_lighting.py'):
                path = root / file
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text('test')
            hits = source_hints('cathedral lighting', root)
            self.assertEqual(hits, ['engine/src/cathedral_lighting.cpp'])
    def test_no_hits(self):
        with tempfile.TemporaryDirectory() as temp:
            self.assertEqual(source_hints('unfindable_identifier_987654', Path(temp)), [])
            self.assertEqual(prompt_hints('unfindable_identifier_987654', Path(temp)), '')
    def test_bounded(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            for n in range(30):
                f = root / 'engine' / f'vault_{n}.cpp'
                f.parent.mkdir(parents=True, exist_ok=True)
                f.write_text('')
            self.assertEqual(len(source_hints('vault support', root)), 12)

if __name__ == '__main__':
    unittest.main()
