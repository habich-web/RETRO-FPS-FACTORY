import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from agent_intelligence import plan_tasks, task_category, read_memory, record_verified, detect_metrics, compare_metrics

class AgentIntelligenceTests(unittest.TestCase):
    def test_priority_order_opt_in(self):
        tasks = [(0, 'Improve procedural enemies'), (1, 'Fix regression test'), (2, 'Improve FPS performance')]
        self.assertEqual(plan_tasks(tasks), tasks)
        self.assertEqual([i for i, _ in plan_tasks(tasks, reorder=True)], [1, 2, 0])
    def test_memory(self):
        with tempfile.TemporaryDirectory() as directory:
            record_verified(directory, 'Fix cathedral doorway', ['engine/renderer.cpp'], 4.1, 2.0)
            self.assertIn('engine/renderer.cpp', read_memory(directory))
    def test_metrics(self):
        self.assertEqual(detect_metrics('FPS: 30.5\nOpenGL submissions: 12000\n'), {'fps': 30.5, 'submissions': 12000})
        self.assertEqual(compare_metrics({'fps': 30}, {'fps': 25}), 'REGRESSION')
        self.assertEqual(compare_metrics({'fps': 30}, {}), 'NOT_VERIFIED')
        self.assertEqual(compare_metrics({'fps': 30}, {'fps': 30}), 'PASS')
    def test_category(self):
        self.assertEqual(task_category('Fix vault support'), 'regression')

if __name__ == '__main__':
    unittest.main()
