"""Compare the two vault render paths using identical executable and seed."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
from cathedral_sweep import changed, crop

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("exe", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    exe = args.exe.resolve()
    # The sector demo is a separate CMake target and does not implement this switch.
    # Fail closed until the active renderer exposes independently verified path evidence.
    if exe.stem.lower() == "retro_fps_sector_demo":
        parser.error("Sector demo does not implement RETRO_FPS_INDEXED_VAULT; A/B evidence would be invalid")
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    sweep = Path(__file__).with_name("cathedral_sweep.py").resolve()
    for name, mode in (("legacy", "0"), ("indexed", "1")):
        subprocess.run([sys.executable, str(sweep), str(exe), str(output/name), "--full"],
                       env={**os.environ, "RETRO_FPS_INDEXED_VAULT": mode,
                            "GITHUB_EVENT_NAME": "renderer_ab"}, check=True)
    before, after = [json.loads((output/name/"summary.json").read_text())
                     for name in ("legacy", "indexed")]
    report = {"views": [], "timings": [], "pass": True}
    if [g["pitch"] for g in before] != [0, 32] or [g["pitch"] for g in after] != [0, 32]:
        raise ValueError("Incomplete A/B camera coverage")
    for old, new in zip(before, after):
        pitch = old["pitch"]
        if pitch != new["pitch"]:
            raise ValueError("Mismatched pitch")
        legacy, indexed = old["median_frame_ms"], new["median_frame_ms"]
        import math
        if not all(isinstance(v, (int, float)) and math.isfinite(v) and v > 0 for v in (legacy, indexed)):
            raise ValueError("Invalid A/B frame timings")
        report["timings"].append({"pitch": pitch, "legacy_ms": legacy,
                                  "indexed_ms": indexed, "legacy_fps_equivalent": 1000/legacy,
                                  "indexed_fps_equivalent": 1000/indexed,
                                  "frame_time_reduction_percent": 100*(legacy-indexed)/legacy})
        for i in range(0, 32, 8):
            name = f"pitch{pitch}.csv-{i}-normal.bmp"
            a, b = [output/mode/name for mode in ("legacy", "indexed")]
            if a.read_bytes()[18:26] != b.read_bytes()[18:26]:
                raise ValueError("Mismatched resolution")
            delta = changed(crop(a), crop(b))
            identical = a.read_bytes() == b.read_bytes()
            report["views"].append({"pitch": pitch, "frame": i, "changed_fraction": delta,
                                    "identical": identical})
            report["pass"] &= identical
    (output/"renderer_ab.json").write_text(json.dumps(report, indent=2))
    if not report["pass"]:
        raise SystemExit("Renderer A/B images differ; inspect before enabling indexed mode")

if __name__ == "__main__":
    main()
