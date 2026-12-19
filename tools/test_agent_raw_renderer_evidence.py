"""Opt-in raw per-frame benchmark capture; synthetic executable responses only."""
import contextlib
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest import mock

spec = importlib.util.spec_from_file_location('raw_perf', Path(__file__).resolve().parents[1] / 'tools/performance_regression.py')
perf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(perf)


class RawRendererEvidenceTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.exe = self.root / 'demo.exe'
        self.exe.write_bytes(b'fixture executable identity')
        self.evidence = self.root / 'raw-evidence'
        self.calls = []
        self.raw = {}
        self.revision = 'a' * 40

    def fake_launch(self, command, **kwargs):
        seed = int(command[command.index('--seed') + 1])
        frames = int(command[command.index('--regression-frames') + 1])
        target = Path(command[command.index('--regression-csv') + 1])
        repeat = sum(old_seed == seed for old_seed in self.calls)
        self.calls.append(seed)
        raw = ('seed,frame,width,height,frame_ms,gl_submissions,architectural_primitives\r\n'
               + ''.join(f'{seed},{i},1280,720,{10 + repeat},100,200\r\n'
                         for i in range(frames))).encode()
        target.write_bytes(raw)
        self.raw[(seed, repeat)] = raw
        return mock.Mock(stderr='FPS_BENCHMARK_DEVICE: vendor=X | renderer=Y | gl_version=4.5\n'
                         f'FPS_BENCHMARK_CONTEXT: mode=fixed-regression seed={seed} size_known=1 swap_known=1\n')

    def capture(self, seeds=(1, 42), frames=2, repeats=2):
        return perf.collect(self.exe, seeds, frames, repeats, 5,
                            raw_evidence_dir=self.evidence, source_revision=self.revision)

    def test_retains_every_validated_raw_sample_with_identity(self):
        with mock.patch.object(perf.subprocess, 'run', side_effect=self.fake_launch):
            report = self.capture()
        manifest = json.loads((self.evidence/'manifest.json').read_text())
        self.assertEqual(self.calls, [1, 1, 42, 42])
        self.assertEqual(manifest['kind'], 'renderer-benchmark')
        self.assertIs(manifest['gameplay_verified'], False)
        self.assertIs(manifest['producer_authenticated'], False)
        self.assertIs(manifest['capture_complete'], True)
        self.assertEqual(manifest['source_revision_declared'], self.revision)
        self.assertEqual(manifest['executable_sha256'], hashlib.sha256(self.exe.read_bytes()).hexdigest())
        self.assertEqual(manifest['viewport'], [1280, 720])
        self.assertEqual(len(manifest['samples']), 4)
        self.assertEqual(manifest['total_bytes'], sum(len(raw) for raw in self.raw.values()))
        for sample in manifest['samples']:
            raw = self.raw[(sample['seed'], sample['repeat'])]
            self.assertEqual((self.evidence/sample['path']).read_bytes(), raw)
            self.assertEqual(sample['sha256'], hashlib.sha256(raw).hexdigest())
            self.assertEqual(sample['bytes'], len(raw))
            self.assertIn('renderer=Y', sample['benchmark_context']['device'])
        self.assertEqual(report['seeds']['42']['metrics']['frame_ms'], 10.5)

    def test_default_collection_preserves_legacy_report(self):
        with mock.patch.object(perf.subprocess, 'run', side_effect=self.fake_launch):
            old = perf.collect(self.exe, [1, 42], 2, 2, 5)
            self.assertFalse(self.evidence.exists())
            self.calls.clear()
            new = self.capture()
        self.assertEqual(old, new)

    def test_incomplete_capture_keeps_first_sample_but_no_manifest(self):
        def launch(command, **kwargs):
            if self.calls:
                raise perf.subprocess.TimeoutExpired(command, 5)
            return self.fake_launch(command, **kwargs)
        with mock.patch.object(perf.subprocess, 'run', side_effect=launch):
            with self.assertRaises(perf.subprocess.TimeoutExpired):
                self.capture()
        self.assertTrue((self.evidence/'seed-1/repeat-000/frames.csv').is_file())
        self.assertFalse((self.evidence/'manifest.json').exists())

    def test_executable_change_prevents_complete_manifest(self):
        def launch(command, **kwargs):
            result = self.fake_launch(command, **kwargs)
            self.exe.write_bytes(b'updated binary')
            return result
        with mock.patch.object(perf.subprocess, 'run', side_effect=launch):
            with self.assertRaisesRegex(ValueError, 'executable changed'):
                self.capture()
        self.assertFalse((self.evidence/'manifest.json').exists())

    def test_existing_directory_rejected_before_launch(self):
        self.evidence.mkdir()
        (self.evidence/'manifest.json').write_text('prior run')
        with mock.patch.object(perf.subprocess, 'run') as launch:
            with self.assertRaisesRegex(ValueError, 'already exists'):
                self.capture()
            launch.assert_not_called()
        self.assertEqual((self.evidence/'manifest.json').read_text(), 'prior run')

    def test_invalid_revision_rejected_before_launch(self):
        self.revision = 'short'
        with mock.patch.object(perf.subprocess, 'run') as launch:
            with self.assertRaisesRegex(ValueError, 'full lowercase'):
                self.capture()
            launch.assert_not_called()

    def test_aggregate_limit_rejects_capture(self):
        with mock.patch.object(perf, 'MAX_EVIDENCE_BYTES', 1), mock.patch.object(perf.subprocess, 'run', side_effect=self.fake_launch):
            with self.assertRaisesRegex(ValueError, 'aggregate size limit'):
                self.capture()
        self.assertFalse((self.evidence/'manifest.json').exists())

    def test_file_size_limit_rejects_capture(self):
        with mock.patch.object(perf, 'MAX_SAMPLE_BYTES', 1), mock.patch.object(perf.subprocess, 'run', side_effect=self.fake_launch):
            with self.assertRaisesRegex(ValueError, 'size limit'):
                self.capture()
        self.assertFalse((self.evidence/'manifest.json').exists())

    def test_duplicate_csv_header_rejected(self):
        raw = (b'seed,frame,width,height,frame_ms,frame_ms,gl_submissions,architectural_primitives\n'
               b'1,0,8,8,16,32,1,1\n')
        with self.assertRaisesRegex(ValueError, 'headers'):
            perf.parse_sample(raw, 1, 1)

    def test_malformed_csv_row_rejected(self):
        raw = (b'seed,frame,width,height,frame_ms,gl_submissions,architectural_primitives\n'
               b'1,0,8,8,16,1,1,unexpected\n')
        with self.assertRaisesRegex(ValueError, 'malformed'):
            perf.parse_sample(raw, 1, 1)

    def test_context_change_prevents_complete_manifest(self):
        def launch(command, **kwargs):
            result = self.fake_launch(command, **kwargs)
            return mock.Mock(stderr=result.stderr.replace('renderer=Y', f'renderer={len(self.calls)}'))
        with mock.patch.object(perf.subprocess, 'run', side_effect=launch):
            with self.assertRaisesRegex(ValueError, 'context changed'):
                self.capture()
        self.assertFalse((self.evidence/'manifest.json').exists())

    def test_cli_record_with_raw_evidence(self):
        out = self.root/'report.json'
        argv = ['performance_regression.py', 'record', '--exe', str(self.exe), '--seeds', '1',
                '--frames', '2', '--repeats', '1', '--out', str(out),
                '--raw-evidence-dir', str(self.evidence), '--source-revision', self.revision]
        with mock.patch('sys.argv', argv), mock.patch.object(perf.subprocess, 'run', side_effect=self.fake_launch), contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(perf.main(), 0)
        self.assertTrue(out.is_file())
        self.assertTrue((self.evidence/'manifest.json').is_file())

    def test_cli_rejects_report_path_inside_evidence_before_launch(self):
        argv = ['performance_regression.py', 'record', '--exe', str(self.exe),
                '--out', str(self.evidence/'manifest.json'), '--raw-evidence-dir',
                str(self.evidence), '--source-revision', self.revision]
        with mock.patch('sys.argv', argv), mock.patch.object(perf.subprocess, 'run') as launch, contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaises(SystemExit) as error:
                perf.main()
            self.assertEqual(error.exception.code, 2)
            launch.assert_not_called()

    def test_cli_check_keeps_raw_evidence_on_regression(self):
        baseline = self.root/'baseline.json'
        old = perf.collect
        with mock.patch.object(perf.subprocess, 'run', side_effect=self.fake_launch):
            report = old(self.exe, [1], 2, 1, 5)
        baseline.write_text(json.dumps(report))
        candidate = self.root/'candidate.json'
        with mock.patch('sys.argv', ['performance_regression.py', 'check', str(baseline), '--exe', str(self.exe),
                                    '--candidate-out', str(candidate), '--raw-evidence-dir', str(self.evidence),
                                    '--source-revision', self.revision, '--frame-percent', '0']), mock.patch.object(perf.subprocess, 'run', side_effect=self.fake_launch), contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(perf.main(), 1)
        self.assertTrue(candidate.is_file())
        self.assertTrue((self.evidence/'manifest.json').is_file())


if __name__ == '__main__':
    unittest.main()
