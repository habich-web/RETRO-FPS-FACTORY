#!/usr/bin/env python3
"""Create a compact complete SOURCE release; never deletes local project files."""
import argparse
import os
import pathlib
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
def exclude(rel):
    p = rel.as_posix().lower()
    parts = p.split("/")
    if "__pycache__" in parts or ".pytest_cache" in parts or ".mypy_cache" in parts:
        return True
    if p.startswith(("tools/cache/", "dist/", "build/", "logs/", "reports/cathedral_visual/",
                     "reports/chatgpt_sync/outgoing/")):
        return True
    if p in ("reports/cathedral_send_to_chatgpt.zip", "reports/fps_benchmark_stdout.log",
             "reports/autonomous_development.zip"):
        return True
    return False

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=pathlib.Path, default=ROOT / "reports" / "RETRO_FPS_FACTORY_LEAN_SOURCE.zip")
    args = parser.parse_args()
    output = args.output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    count = 0
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6, allowZip64=True) as z:
        for path in sorted(ROOT.rglob("*")):
            if not path.is_file() or path.is_symlink() or path.resolve() == output:
                continue
            rel = path.relative_to(ROOT)
            if exclude(rel):
                continue
            z.write(path, "Tosty/" + rel.as_posix())
            count += 1
    with zipfile.ZipFile(output) as z:
        bad = z.testzip()
        if bad:
            raise RuntimeError("ZIP integrity failed: " + bad)
    print(f"PASS: {count} files; {output.stat().st_size / (1024*1024):.1f} MiB")
    print(f"Source ZIP: {output}")
    print("Existing local caches, reports, Git history and builds were NOT deleted.")
if __name__ == "__main__":
    main()
