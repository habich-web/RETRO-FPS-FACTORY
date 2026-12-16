"""Regression tests for real gameplay benchmark validation."""
import importlib.util
import math
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

spec = importlib.util.spec_from_file_location('verifier', Path(__file__).with_name('verify_auto_fps.py'))
verifier = importlib.util.module_from_spec(spec)
spec.loader.exec_module(verifier)


class FPSVerifierTests(unittest.TestCase):
    def make_csv(self, directory, body):
        path = Path(directory) / 'fps.csv'
        path.write_text('elapsed_s,frames,average_fps,average_render_submit_ms,average_swap_wait_ms\n'+body)
        return path

    def test_correct_fps_uses_elapsed_time_not_fast_frame_weighting(self):
        with TemporaryDirectory() as directory:
            body = ''.join(f'5,{fps*5},{fps},1.5,0.5\n' for fps in (10,20,30,40,50))
            csv = self.make_csv(directory, body)
            count, frames, seconds, fps = verifier.summarize(csv)
            self.assertEqual((count, frames, seconds), (5, 750, 25.0))
            self.assertEqual(fps, 30.0)
            self.assertEqual(verifier.main([str(csv)]), 0)

    def test_invalid_fps_samples_and_stale_file_fail_closed(self):
        with TemporaryDirectory() as directory:
            good = '5,100,20,1,1\n'*5
            csv = self.make_csv(directory, good)
            with self.assertRaisesRegex(ValueError, 'stale'):
                verifier.summarize(csv, now=csv.stat().st_mtime+181)
            for bad in ['0,100,20,1,1\n','5,0,20,1,1\n',
                        '5,100,nan,1,1\n','5,100,20,-1,1\n',
                        '5,100,20,1,inf\n','5,not-a-number,20,1,1\n']:
                csv = self.make_csv(directory, bad*5)
                with self.subTest(bad=bad), self.assertRaises(ValueError):
                    verifier.summarize(csv)
            csv = self.make_csv(directory, '1,100,100,1,1\n'*5)
            with self.assertRaisesRegex(ValueError, 'too short'):
                verifier.summarize(csv)

    def test_missing_and_empty_files_fail(self):
        with TemporaryDirectory() as directory:
            missing = Path(directory)/'not-here.csv'
            with self.assertRaises(ValueError):
                verifier.summarize(missing)
            csv = self.make_csv(directory, '')
            with self.assertRaisesRegex(ValueError, 'incomplete'):
                verifier.summarize(csv)


if __name__ == '__main__':
    unittest.main()
