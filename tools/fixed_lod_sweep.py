"""Compare experimental architecture LOD with default rendering, not gameplay."""
import argparse
import hashlib
import json
import math
import os
import re
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from fixed_cache_sweep import ROOT, GAME, FRAMES, parse

FLAGS = ("RETRO_FPS_DETAIL_LOD", "RETRO_FPS_VAULT_LOD", "RETRO_FPS_ARCH_FAR_CULL")

VARIANTS = {'all': FLAGS, 'detail': FLAGS[:1], 'vault': FLAGS[1:2],
            'far': FLAGS[2:], 'combined': FLAGS + ('RETRO_FPS_CACHED_WALL_ARRAYS',),
            'vbo': ('RETRO_FPS_CACHED_WALL_ARRAYS','RETRO_FPS_WALL_VBO'),
            'vbo_incremental': ('RETRO_FPS_CACHED_WALL_ARRAYS','RETRO_FPS_WALL_VBO'),
            'combined_vbo': FLAGS + ('RETRO_FPS_CACHED_WALL_ARRAYS','RETRO_FPS_WALL_VBO')}

def rotation_environment(source, variant, enabled):
    env = {k:v for k,v in source.items() if not k.upper().startswith("RETRO_FPS_")}
    if variant == 'vbo_incremental':
        env['RETRO_FPS_CACHED_WALL_ARRAYS'] = '1'
    if enabled:
        env.update(dict.fromkeys(VARIANTS[variant], "1"))
    return env

def rotation_metrics(times):
    """Report within-run distribution, not percentiles of rotation averages."""
    ordered = sorted(times)
    middle = len(ordered) // 2
    median = (ordered[middle] if len(ordered) % 2 else
              ordered[middle - 1] / 2 + ordered[middle] / 2)
    p95 = ordered[(95 * len(ordered) + 99) // 100 - 1]
    return {"median_ms": median, "p95_ms": p95,
            "mean_ms": math.fsum(t / len(times) for t in times)}


def compare(runs):
    if len(runs) != 4:
        raise ValueError("Expected four rotations")
    if any(key[:2] != runs[0][0][:2] for key, _ in runs):
        raise ValueError("Device or camera mismatch")
    if runs[0][0][2] != runs[3][0][2] or runs[1][0][2] != runs[2][0][2]:
        raise ValueError("Geometry differs within same setting")
    totals = [sum(times) for _, times in runs]
    if any(len(times) != FRAMES or any(not math.isfinite(t) or t <= 0 for t in times) for _, times in runs):
        raise ValueError("Invalid frame times")
    off, on = totals[0]+totals[3], totals[1]+totals[2]
    if not all(math.isfinite(t) and t > 0 for t in (off,on)):
        raise ValueError("Invalid totals")
    counts = [sum(key[2]) for key, _ in runs]
    change = 100*(on/off-1)
    if not math.isfinite(change):
        raise ValueError("Invalid timing change")
    rotations = [dict(setting=setting, **rotation_metrics(times))
                 for setting, (_, times) in zip(("off", "on", "on", "off"), runs)]
    # Adjacent A/B pairs have opposite ordering; disagreement warns against
    # treating the pooled average as a reproducible improvement. Advisory only.
    pair_changes = [100 * (totals[1] / totals[0] - 1),
                    100 * (totals[2] / totals[3] - 1)]
    if not all(math.isfinite(value) for value in pair_changes):
        raise ValueError("Invalid paired timing change")
    pair_agreement = ("faster" if all(value < 0 for value in pair_changes) else
                      "slower" if all(value > 0 for value in pair_changes) else
                      "mixed_or_tied")
    return dict(mode="fixed camera, rendering only", flags=FLAGS, order=["off","on","on","off"],
                adjacent_pair_change_percent=pair_changes,
                adjacent_pair_direction=pair_agreement,
                frames_per_run=FRAMES, rotation_metrics=rotations, baseline_ms_per_frame=off/(2*FRAMES),
                lod_ms_per_frame=on/(2*FRAMES), frame_time_change_percent=change,
                architecture_primitives_per_rotation=counts, device=runs[0][0][0], context=runs[0][0][1])

def verify_vbo(log, enabled):
    lines = [line for line in log.splitlines() if line.startswith("WALL_VBO_MEASURED:")]
    if not enabled:
        if lines:
            raise ValueError("Unexpected VBO activity")
        return
    if len(lines) != 1:
        raise ValueError("Missing or duplicate VBO evidence")
    match = re.fullmatch(r"WALL_VBO_MEASURED: batches=(\d+) hits=(\d+) uploaded_bytes=(\d+) buffers=(\d+) fallbacks=(\d+)", lines[0])
    if not match:
        raise ValueError("Invalid VBO evidence")
    batches, hits, uploaded, buffers, fallbacks = map(int, match.groups())
    if not batches or not hits or not buffers or fallbacks:
        raise ValueError("VBO inactive or fallback observed")
    return dict(batches=batches, hits=hits, uploaded_bytes=uploaded, buffers=buffers, fallbacks=fallbacks)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--variant', choices=tuple(VARIANTS), default='all')
    variant = parser.parse_args().variant
    selected = VARIANTS[variant]
    report = ROOT / 'reports' / ('fixed_lod_sweep.json' if variant == 'all' else f'fixed_lod_{variant}.json')
    report.parent.mkdir(exist_ok=True)
    report.unlink(missing_ok=True)
    exe = GAME / "retro_fps_sector_demo.exe"
    def identity():
        return hashlib.sha256(exe.read_bytes()).hexdigest()
    before = identity()
    runs = []
    vbo_evidence = []
    with TemporaryDirectory() as folder:
        for i, enabled in enumerate((False,True,True,False)):
            env = rotation_environment(os.environ, variant, enabled)
            path = Path(folder) / f"{i}.csv"
            result = subprocess.run([str(exe),"--seed","18484","--regression-frames",str(FRAMES),"--regression-csv",str(path)],
                                    cwd=GAME,env=env,check=True,timeout=300,capture_output=True)
            if identity() != before:
                raise ValueError("Executable changed during benchmark rotation")
            log = result.stderr.decode(errors="replace")
            vbo_evidence.append(verify_vbo(log, enabled and "RETRO_FPS_WALL_VBO" in selected))
            runs.append(parse(path, log, "RETRO_FPS_CACHED_WALL_ARRAYS" in env,
                              vbo=enabled and "RETRO_FPS_WALL_VBO" in selected))
    if identity() != before:
        raise ValueError("Executable changed during benchmark")
    summary = compare(runs)
    if variant == "vbo_incremental" and runs[0][0][2] != runs[1][0][2]:
        raise ValueError("Geometry changed during isolated VBO comparison")
    summary["baseline_flags"] = ("RETRO_FPS_CACHED_WALL_ARRAYS",) if variant == "vbo_incremental" else ()
    summary["flags"] = selected
    summary["variant"] = variant
    summary["vbo_evidence_by_rotation"] = vbo_evidence
    summary["executable_sha256"] = before
    report.write_text(json.dumps(summary,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(summary,indent=2))

if __name__ == "__main__":
    main()
