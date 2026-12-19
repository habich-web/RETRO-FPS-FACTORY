"""Seed-matched sector renderer regression collection and comparison (stdlib only)."""
import argparse
import csv
import hashlib
import io
import json
import math
import re
from pathlib import Path
import statistics
import subprocess
import tempfile

METRICS = ('frame_ms', 'gl_submissions', 'architectural_primitives')
MAX_SAMPLE_BYTES = 16 * 1024 * 1024
MAX_EVIDENCE_BYTES = 256 * 1024 * 1024


def validate_report(report):
    if report['schema'] != 1 or report['workload'] != 'sector-initial-state-yaw-v1':
        raise ValueError('unsupported schema or workload')
    for key, maximum in (('frames', 100000), ('repeats', 100)):
        value = report[key]
        if type(value) is not int or not 1 <= value <= maximum:
            raise ValueError(f'invalid {key}')
    if report['warmup_frames'] != 60:
        raise ValueError('unsupported warmup_frames')
    viewport = report['viewport']
    if not isinstance(viewport, list) or len(viewport) != 2 or any(type(v) is not int or v <= 0 for v in viewport):
        raise ValueError('invalid viewport')
    if not isinstance(report['seeds'], dict) or not report['seeds']:
        raise ValueError('seed sets must be nonempty')
    for seed, result in report['seeds'].items():
        if not isinstance(seed, str) or not seed.isascii() or not seed.isdecimal() or str(int(seed)) != seed or not 0 <= int(seed) <= 0xffffffff:
            raise ValueError('report seeds must be canonical uint32 values')
        context = result.get('benchmark_context')
        if context is not None and (not isinstance(context, dict) or set(context) != {'device', 'context'} or
                any(not isinstance(value, str) or not value.strip() for value in context.values())):
            raise ValueError('invalid report benchmark context')
        for metric in METRICS:
            value = result['metrics'][metric]
            if type(value) not in (int, float) or not math.isfinite(value) or value < 0:
                raise ValueError('invalid report metric')


def read_sample_bytes(path):
    if path.is_symlink() or not path.is_file():
        raise ValueError('missing or unsafe frame CSV')
    with path.open('rb') as stream:
        raw = stream.read(MAX_SAMPLE_BYTES + 1)
    if len(raw) > MAX_SAMPLE_BYTES:
        raise ValueError('frame CSV exceeds size limit')
    return raw


def parse_sample(raw, seed, frames):
    reader = csv.DictReader(io.StringIO(raw.decode('utf-8-sig'), newline=''), strict=True)
    required = {'seed', 'frame', 'width', 'height', *METRICS}
    fields = reader.fieldnames or []
    if len(fields) != len(set(fields)) or not required <= set(fields):
        raise ValueError('invalid native frame CSV headers')
    values = {key: [] for key in METRICS}
    dimensions = set()
    for index, row in enumerate(reader):
        if index >= frames or None in row or any(v is None for v in row.values()):
            raise ValueError('malformed or unexpected frame CSV row')
        if int(row['seed']) != seed or int(row['frame']) != index:
            raise ValueError('seed/frame sequence mismatch')
        dimensions.add((int(row['width']), int(row['height'])))
        for key in METRICS:
            value = float(row[key])
            if not math.isfinite(value) or value < 0 or (key == 'frame_ms' and value == 0):
                raise ValueError(f'invalid {key}')
            values[key].append(value)
    if len(values['frame_ms']) != frames:
        raise ValueError(f'expected {frames} frames, got {len(values["frame_ms"])}')
    if len(dimensions) != 1 or min(next(iter(dimensions))) <= 0:
        raise ValueError('invalid or changing viewport')
    return {key: statistics.mean(v) for key, v in values.items()}, list(dimensions.pop())


def read_sample(path, seed, frames):
    return parse_sample(read_sample_bytes(path), seed, frames)


def executable_digest(path):
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


class RawRendererEvidence:
    """Write opt-in renderer evidence; a missing manifest means incomplete capture."""
    def __init__(self, path, exe, revision, seeds, frames, repeats):
        if not isinstance(revision, str) or not re.fullmatch('[0-9a-f]{40}', revision):
            raise ValueError('raw evidence requires a full lowercase source revision')
        if not seeds or any(type(seed) is not int or not 0 <= seed <= 0xffffffff for seed in seeds) or len(set(seeds)) != len(seeds):
            raise ValueError('raw evidence requires distinct uint32 seeds')
        if type(frames) is not int or not 1 <= frames <= 100000 or type(repeats) is not int or not 1 <= repeats <= 100:
            raise ValueError('invalid raw evidence frame or repeat count')
        self.root = Path(path)
        # No overwriting an earlier run, even if it is incomplete.
        if self.root.exists() or self.root.is_symlink():
            raise ValueError('raw evidence directory already exists')
        self.exe = exe
        self.sha = executable_digest(exe)
        self.root.mkdir(parents=True, exist_ok=False)
        self.samples = []
        self.total_bytes = 0
        self.manifest = {
            'schema': 1, 'kind': 'renderer-benchmark',
            'gameplay_verified': False, 'producer_authenticated': False,
            'source_revision_declared': revision, 'executable_sha256': self.sha,
            'workload': 'sector-initial-state-yaw-v1', 'warmup_frames': 60,
            'frames': frames, 'repeats': repeats, 'seeds': list(seeds),
        }

    def add(self, seed, repeat, raw, size, context):
        if self.total_bytes + len(raw) > MAX_EVIDENCE_BYTES:
            raise ValueError('raw evidence exceeds aggregate size limit')
        relative = Path(f'seed-{seed}') / f'repeat-{repeat:03d}' / 'frames.csv'
        target = self.root / relative
        target.parent.mkdir(parents=True, exist_ok=False)
        with target.open('xb') as stream:
            stream.write(raw)
        self.total_bytes += len(raw)
        self.samples.append({
            'seed': seed, 'repeat': repeat, 'path': relative.as_posix(),
            'sha256': hashlib.sha256(raw).hexdigest(), 'bytes': len(raw),
            'viewport': size, 'benchmark_context': context,
        })

    def finish(self, viewport):
        if executable_digest(self.exe) != self.sha:
            raise ValueError('executable changed during benchmark capture')
        if len(self.samples) != len(self.manifest['seeds']) * self.manifest['repeats']:
            raise ValueError('incomplete raw benchmark capture')
        manifest = dict(self.manifest, capture_complete=True, viewport=viewport,
                        samples=self.samples, total_bytes=self.total_bytes)
        # Publish only after every sample and the executable identity were checked.
        temporary = self.root / 'manifest.json.tmp'
        with temporary.open('x', encoding='utf-8') as stream:
            json.dump(manifest, stream, indent=2, allow_nan=False)
            stream.write('\n')
        temporary.replace(self.root / 'manifest.json')


def benchmark_context(stderr):
    """Preserve exactly the once-only metadata from the actual sector binary.
    Old executables without both markers remain readable but unverified.
    """
    prefixes = {'device': 'FPS_BENCHMARK_DEVICE: ', 'context': 'FPS_BENCHMARK_CONTEXT: '}
    result = {}
    for key, prefix in prefixes.items():
        matches = [line[len(prefix):] for line in stderr.splitlines() if line.startswith(prefix)]
        if len(matches) > 1 or (matches and not matches[0].strip()):
            raise ValueError(f'invalid benchmark {key} metadata')
        if matches:
            result[key] = matches[0]
    if result and result.keys() != prefixes.keys():
        raise ValueError('incomplete benchmark context')
    return result or None


def collect(exe, seeds, frames, repeats, timeout, *, raw_evidence_dir=None, source_revision=None):
    if (raw_evidence_dir is None) != (source_revision is None):
        raise ValueError('raw evidence directory and source revision must be supplied together')
    seeds = list(seeds)
    evidence = (RawRendererEvidence(raw_evidence_dir, exe, source_revision, seeds, frames, repeats)
                if raw_evidence_dir is not None else None)
    results = {}
    viewport = None
    for seed in seeds:
        samples = []
        contexts = []
        for repeat in range(repeats):
            with tempfile.TemporaryDirectory(prefix='rff_perf_') as directory:
                target = Path(directory) / 'frames.csv'
                process = subprocess.run([str(exe), '--seed', str(seed), '--regression-frames', str(frames),
                                '--regression-csv', str(target)], cwd=exe.parent,
                               check=True, timeout=timeout, capture_output=True, text=True)
                raw = read_sample_bytes(target)
                sample, size = parse_sample(raw, seed, frames)
                if viewport is not None and size != viewport:
                    raise ValueError('viewport changed between runs')
                viewport = size
                context = benchmark_context(process.stderr)
                if evidence is not None:
                    evidence.add(seed, repeat, raw, size, context)
                samples.append(sample)
                contexts.append(context)
        if any(c != contexts[0] for c in contexts):
            raise ValueError('benchmark context changed between repeats')
        results[str(seed)] = {'samples': samples, 'benchmark_context': contexts[0], 'metrics': {
            key: statistics.median(s[key] for s in samples) for key in METRICS}}
    if evidence is not None:
        evidence.finish(viewport)
    return {'schema': 1, 'workload': 'sector-initial-state-yaw-v1', 'frames': frames,
            'warmup_frames': 60, 'repeats': repeats, 'viewport': viewport,
            'executable': str(exe), 'seeds': results}


def compare(old, new, limits):
    validate_report(old)
    validate_report(new)
    if any(type(limits[key]) not in (int, float) or not math.isfinite(limits[key]) or limits[key] < 0 for key in METRICS):
        raise ValueError('thresholds must be finite and nonnegative')
    for key in ('schema', 'workload', 'frames', 'warmup_frames', 'repeats', 'viewport'):
        if old[key] != new[key]:
            raise ValueError(f'incompatible {key}')
    if not old['seeds'] or old['seeds'].keys() != new['seeds'].keys():
        raise ValueError('seed sets must match and be nonempty')
    changes = []
    context_verified = True
    for seed in old['seeds']:
        a, b = (report['seeds'][seed].get('benchmark_context') for report in (old, new))
        if a is not None and b is not None and a != b:
            raise ValueError(f'incompatible benchmark device or camera context for seed {seed}')
        if (a is None or b is None or 'unknown' in a['device'].lower() or
                'size_known=1' not in a['context'] or 'swap_known=1' not in a['context']):
            context_verified = False
        for metric in METRICS:
            before, after = (report['seeds'][seed]['metrics'][metric] for report in (old, new))
            if any(not isinstance(v, (int, float)) or not math.isfinite(v) or v < 0 for v in (before, after)):
                raise ValueError('invalid report metric')
            percent = (after / before - 1) * 100 if before else (0 if after == 0 else None)
            failed = after > before * (1 + limits[metric] / 100)
            changes.append(dict(seed=seed, metric=metric, baseline=before, candidate=after,
                                change_percent=percent, regression=failed))
    return {'passed': not any(c['regression'] for c in changes),
            'benchmark_context_verified': context_verified,
            'threshold_percent': limits, 'changes': changes}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    record = commands.add_parser('record')
    record.add_argument('--exe', type=Path, required=True)
    record.add_argument('--seeds', type=int, nargs='+', default=[1, 42, 12345])
    record.add_argument('--frames', type=int, default=360)
    record.add_argument('--repeats', type=int, default=3)
    record.add_argument('--timeout', type=float, default=180)
    record.add_argument('--out', type=Path, required=True)
    check = commands.add_parser('check', help='collect a candidate using baseline settings and compare')
    check.add_argument('baseline', type=Path)
    check.add_argument('--exe', type=Path, required=True)
    check.add_argument('--candidate-out', type=Path, required=True)
    check.add_argument('--timeout', type=float, default=180)
    diff = commands.add_parser('compare')
    diff.add_argument('baseline', type=Path)
    diff.add_argument('candidate', type=Path)
    for command in (diff, check):
        command.add_argument('--frame-percent', type=float, default=10)
        command.add_argument('--submission-percent', type=float, default=0)
        command.add_argument('--primitive-percent', type=float, default=0)
        command.add_argument('--out', type=Path)
    for command in (record, check):
        command.add_argument('--raw-evidence-dir', type=Path,
                             help='new directory for validated per-repeat renderer CSVs')
        command.add_argument('--source-revision',
                             help='declared full commit SHA of the executable source')
    args = parser.parse_args()
    try:
        capture_options = {}
        if args.command in ('record', 'check'):
            if (args.raw_evidence_dir is None) != (args.source_revision is None):
                raise ValueError('use --raw-evidence-dir and --source-revision together')
            if args.raw_evidence_dir is not None:
                evidence_path = args.raw_evidence_dir.resolve()
                protected = [args.exe]
                outputs = [args.out] if args.command == 'record' else [args.baseline, args.candidate_out, args.out]
                protected.extend(p for p in outputs if p is not None)
                if any(p.resolve().is_relative_to(evidence_path) for p in protected):
                    raise ValueError('raw evidence directory must be separate from executable and JSON reports')
                if any(p is not None and p.resolve() == args.exe.resolve() for p in outputs):
                    raise ValueError('JSON reports must not overwrite the executable')
                capture_options = dict(raw_evidence_dir=args.raw_evidence_dir,
                                       source_revision=args.source_revision)
        if args.command == 'record':
            if not 1 <= args.frames <= 100000 or not 1 <= args.repeats <= 100 or not math.isfinite(args.timeout) or args.timeout <= 0:
                raise ValueError('invalid frames, repeats or timeout')
            if len(set(args.seeds)) != len(args.seeds) or any(not 0 <= s <= 0xffffffff for s in args.seeds):
                raise ValueError('seeds must be unique uint32 values')
            report = collect(args.exe.resolve(strict=True), args.seeds, args.frames, args.repeats, args.timeout, **capture_options)
            status = 0
        else:
            limits = dict(zip(METRICS, (args.frame_percent, args.submission_percent, args.primitive_percent)))
            if any(not math.isfinite(v) or v < 0 for v in limits.values()):
                raise ValueError('thresholds must be finite and nonnegative')
            baseline = json.loads(args.baseline.read_text(encoding='utf-8'))
            validate_report(baseline)
            if args.command == 'check':
                if not math.isfinite(args.timeout) or args.timeout <= 0:
                    raise ValueError('timeout must be finite and positive')
                paths = [args.baseline.resolve(), args.candidate_out.resolve()]
                if args.out:
                    paths.append(args.out.resolve())
                if len(set(paths)) != len(paths):
                    raise ValueError('baseline, candidate and comparison output paths must differ')
                candidate = collect(args.exe.resolve(strict=True), [int(s) for s in baseline['seeds']],
                                    baseline['frames'], baseline['repeats'], args.timeout, **capture_options)
                args.candidate_out.parent.mkdir(parents=True, exist_ok=True)
                args.candidate_out.write_text(json.dumps(candidate, indent=2, allow_nan=False) + '\n', encoding='utf-8')
            else:
                candidate = json.loads(args.candidate.read_text(encoding='utf-8'))
            report = compare(baseline, candidate, limits)
            status = 0 if report['passed'] else 1
        output = json.dumps(report, indent=2, allow_nan=False) + '\n'
        if args.out:
            args.out.parent.mkdir(parents=True, exist_ok=True)
            args.out.write_text(output, encoding='utf-8')
        print(output, end='')
        return status
    except subprocess.CalledProcessError as exc:
        parser.exit(2, f'benchmark process failed: {exc}\n{exc.stderr or chr(10)}')
    except (OSError, ValueError, KeyError, TypeError, csv.Error, subprocess.SubprocessError) as exc:
        parser.exit(2, f'benchmark error: {exc}\n')


if __name__ == '__main__':
    raise SystemExit(main())
