"""Combine two complete, mode-labelled cathedral diagnostic ZIPs."""
import argparse
import json
import zipfile
from pathlib import Path


def package(reports: Path) -> Path:
    sources = [reports / "architecture_ab_normal.zip", reports / "architecture_ab_hidden.zip"]
    for path in sources:
        if not path.is_file():
            raise FileNotFoundError(path)
        with zipfile.ZipFile(path) as archive:
            bad = archive.testzip()
            if bad is not None:
                raise ValueError(f"Corrupt member in {path}: {bad}")
    target = reports / "UPLOAD_TO_CHATGPT_AB.zip"
    manifest = {"release": (Path(__file__).resolve().parents[1] / "VERSION").read_text(encoding="utf-8").strip(), "purpose": "same-seed architecture A/B capture", "normal": sources[0].name, "hidden": sources[1].name, "note": "Both captures use the cathedral test; compare corresponding camera views."}
    with zipfile.ZipFile(target, "w", compression=zipfile.ZIP_DEFLATED) as out:
        out.writestr("AB_MANIFEST.json", json.dumps(manifest, indent=2))
        for source in sources:
            out.write(source, source.name)
    # Quantify the visual difference automatically, then include the evidence.
    # The measurement is informative, never a substitute for visual approval.
    from measure_architecture_ab import measure
    metrics = measure(target)
    metrics_path = reports / "ARCHITECTURE_AB_VISIBILITY.json"
    metrics_path.write_text(json.dumps(metrics, indent=2), encoding="utf-8")
    with zipfile.ZipFile(target, "a", compression=zipfile.ZIP_DEFLATED) as out:
        out.write(metrics_path, metrics_path.name)
    with zipfile.ZipFile(target) as archive:
        assert archive.testzip() is None
    return target


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--reports", type=Path, required=True)
    args = parser.parse_args()
    print("A/B PACKAGE READY:", package(args.reports))
