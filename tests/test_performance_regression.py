import copy
import csv
import importlib.util
import contextlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest import mock

spec = importlib.util.spec_from_file_location('perf', Path(__file__).resolve().parents[1] / 'tools/performance_regression.py')
perf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(perf)


class PerformanceRegressionTests(unittest.TestCase):
    def report(self):
        return dict(schema=1, workload='sector-initial-state-yaw-v1', frames=2,
                    warmup_frames=60, repeats=3, viewport=[1280, 720], seeds={
                        str(seed): {'metrics': dict(zip(perf.METRICS, (10, 100, 200)))}
                        for seed in (1, 42)})

    def test_each_seed_and_metric_is_gated(self):
        for metric in perf.METRICS:
            old = self.report()
            new = copy.deepcopy(old)
            new['seeds']['42']['metrics'][metric] *= 1.2
            result = perf.compare(old, new, dict.fromkeys(perf.METRICS, 10))
            self.assertFalse(result['passed'])
            self.assertEqual(sum(c['regression'] for c in result['changes']), 1)

    def test_equal_and_zero_baselines(self):
        old = self.report()
        self.assertTrue(perf.compare(old, old, dict.fromkeys(perf.METRICS, 0))['passed'])
        old['seeds']['1']['metrics']['frame_ms'] = 0
        result = perf.compare(old, self.report(), dict.fromkeys(perf.METRICS, 0))
        self.assertFalse(result['passed'])
        self.assertIsNone(result['changes'][0]['change_percent'])

    def test_incompatible_and_invalid_reports(self):
        for key, value in [('frames', 3), ('viewport', [640, 480]), ('seeds', {})]:
            candidate = self.report()
            candidate[key] = value
            with self.assertRaises(ValueError):
                perf.compare(self.report(), candidate, dict.fromkeys(perf.METRICS, 0))
        candidate = self.report()
        candidate['seeds']['1']['metrics']['frame_ms'] = float('nan')
        with self.assertRaises(ValueError):
            perf.compare(self.report(), candidate, dict.fromkeys(perf.METRICS, 0))

    def test_csv_validation_and_averaging(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'frames.csv'
            path.write_text('seed,frame,width,height,frame_ms,gl_submissions,architectural_primitives\n'
                            '42,0,1280,720,10,100,200\n42,1,1280,720,20,200,400\n')
            sample, size = perf.read_sample(path, 42, 2)
            self.assertEqual(sample['frame_ms'], 15)
            self.assertEqual(size, [1280, 720])
            with self.assertRaises(ValueError):
                perf.read_sample(path, 42, 3)
            with self.assertRaises(ValueError):
                perf.read_sample(path, 1, 2)

    def test_zero_frame_duration_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'frames.csv'
            path.write_text('seed,frame,width,height,frame_ms,gl_submissions,architectural_primitives\n'
                            '42,0,1280,720,0,100,200\n')
            with self.assertRaisesRegex(ValueError, 'invalid frame_ms'):
                perf.read_sample(path, 42, 1)

    def test_invalid_metadata_cannot_pass_even_when_matching(self):
        for key, value in [('schema', 2), ('workload', 'unknown'), ('frames', 0),
                           ('repeats', True), ('viewport', [0, 720]), ('warmup_frames', 0)]:
            report = self.report()
            report[key] = value
            with self.subTest(key=key), self.assertRaises(ValueError):
                perf.compare(report, report, dict.fromkeys(perf.METRICS, 0))
        for seed in ('01', '-1', '4294967296'):
            report = self.report()
            report['seeds'] = {seed: report['seeds']['1']}
            with self.subTest(seed=seed), self.assertRaises(ValueError):
                perf.validate_report(report)

    def test_check_reuses_baseline_and_preserves_failing_candidate(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            baseline, candidate, comparison = (root / name for name in ('old.json', 'new.json', 'diff.json'))
            baseline.write_text(json.dumps(self.report()), encoding='utf-8')
            executable = root / 'demo.exe'
            executable.touch()
            new = self.report()
            new['seeds']['42']['metrics']['gl_submissions'] += 1
            argv = ['performance_regression.py', 'check', str(baseline), '--exe', str(executable),
                    '--candidate-out', str(candidate), '--out', str(comparison)]
            with mock.patch('sys.argv', argv), mock.patch.object(perf, 'collect', return_value=new) as collect, contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(perf.main(), 1)
            collect.assert_called_once_with(executable.resolve(), [1, 42], 2, 3, 180)
            self.assertEqual(json.loads(candidate.read_text()), new)
            self.assertFalse(json.loads(comparison.read_text())['passed'])
            self.assertEqual(json.loads(baseline.read_text()), self.report())

    def test_check_rejects_overwriting_baseline_before_launch(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'baseline.json'
            path.write_text(json.dumps(self.report()), encoding='utf-8')
            argv = ['performance_regression.py', 'check', str(path), '--exe', str(path),
                    '--candidate-out', str(path)]
            with mock.patch('sys.argv', argv), mock.patch.object(perf, 'collect') as collect, contextlib.redirect_stderr(io.StringIO()):
                with self.assertRaises(SystemExit) as error:
                    perf.main()
                self.assertEqual(error.exception.code, 2)
            collect.assert_not_called()

    def test_collection_launches_each_seed_and_uses_median_of_runs(self):
        calls = []

        def launch(command, **kwargs):
            seed = int(command[command.index('--seed') + 1])
            target = Path(command[command.index('--regression-csv') + 1])
            value = (10, 1000, 20)[len(calls) % 3]
            calls.append(seed)
            target.write_text('seed,frame,width,height,frame_ms,gl_submissions,architectural_primitives\n'
                              f'{seed},0,1280,720,{value},100,200\n', encoding='utf-8')
            self.assertTrue(kwargs['check'])
            self.assertEqual(kwargs['timeout'], 5)
            return mock.Mock(stderr='FPS_BENCHMARK_DEVICE: vendor=X | renderer=Y | gl_version=2.1\nFPS_BENCHMARK_CONTEXT: mode=fixed-regression seed='+str(seed)+' size_known=1 swap_known=1\n')

        with mock.patch.object(perf.subprocess, 'run', side_effect=launch):
            report = perf.collect(Path('demo.exe'), [1, 42], 1, 3, 5)
        self.assertEqual(calls, [1, 1, 1, 42, 42, 42])
        for result in report['seeds'].values():
            self.assertEqual(len(result['samples']), 3)
            self.assertEqual(result['metrics']['frame_ms'], 20)
            self.assertIn('renderer=Y',result['benchmark_context']['device'])
        perf.validate_report(report)

    def test_device_context_must_match_when_available(self):
        old = self.report()
        context = {'device':'vendor=X | renderer=Y | gl_version=2.1',
                   'context':'mode=fixed-regression size_known=1 swap_known=1'}
        for value in old['seeds'].values():
            value['benchmark_context'] = copy.deepcopy(context)
        self.assertTrue(perf.compare(old, old, dict.fromkeys(perf.METRICS, 0))['benchmark_context_verified'])
        new = copy.deepcopy(old)
        new['seeds']['42']['benchmark_context']['device'] = 'software renderer'
        with self.assertRaises(ValueError):
            perf.compare(old, new, dict.fromkeys(perf.METRICS, 0))
        self.assertFalse(perf.compare(self.report(), old, dict.fromkeys(perf.METRICS, 0))['benchmark_context_verified'])
        with self.assertRaises(ValueError):
            perf.benchmark_context('FPS_BENCHMARK_DEVICE: only one marker')
        self.assertIsNone(perf.benchmark_context('old executable output'))


if __name__ == '__main__':
    unittest.main()
