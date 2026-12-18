import unittest
from unittest.mock import patch
from architecture_behavior_checks import cleanup_probe

class ProbeCleanupTests(unittest.TestCase):
    @patch('architecture_behavior_checks.time.sleep')
    @patch('architecture_behavior_checks.shutil.rmtree')
    def test_transient_lock(self, remove, sleep):
        remove.side_effect = [PermissionError('locked'), None]
        cleanup_probe('probe')
        self.assertEqual(remove.call_count, 2)
        sleep.assert_called_once_with(0.5)

    @patch('architecture_behavior_checks.time.sleep')
    @patch('architecture_behavior_checks.shutil.rmtree', side_effect=PermissionError('locked'))
    def test_persistent_lock(self, remove, sleep):
        with patch('builtins.print') as report:
            cleanup_probe('probe')
        self.assertEqual(remove.call_count, 6)
        self.assertEqual(sleep.call_count, 5)
        report.assert_called_once()

    @patch('architecture_behavior_checks.shutil.rmtree', side_effect=OSError('unexpected'))
    def test_other_errors_remain_failures(self, remove):
        with self.assertRaises(OSError):
            cleanup_probe('probe')
