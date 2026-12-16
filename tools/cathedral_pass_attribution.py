"""Compare normal camera with the same camera with the decoration pass disabled.

Diagnostic only: attribution is by pixel difference and does not prove geometry ownership.
"""
from pathlib import Path
import importlib.util
import json
import sys

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("cathedral_visual_audit", HERE / "cathedral_visual_audit.py")
audit_mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit_mod)


def analyze(folder):
    folder = Path(folder)
    normal = folder / "cathedral_room27_junction.bmp"
    isolated = folder / "cathedral_room27_junction_without_architecture.bmp"
    if not normal.exists() or not isolated.exists():
        raise FileNotFoundError("Normal or isolated cathedral capture is missing")
    a = audit_mod.audit(normal, isolated)
    b = audit_mod.audit(isolated, normal)
    report = {
        "normal_green_percent": a["green_percent"],
        "without_architecture_green_percent": b["green_percent"],
        "green_percentage_point_difference": round(a["green_percent"] - b["green_percent"], 3),
        "changed_percent": a["changed_percent"],
        "interpretation": "Difference indicates architectural-pass contribution to the image, not necessarily ownership of every green pixel. Green remaining in isolated capture comes from other passes, textures, lighting or background."
    }
    path = folder / "cathedral_pass_attribution.json"
    path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PASS ATTRIBUTION:", path)
    print(json.dumps(report, indent=2))
    return report

if __name__ == "__main__":
    analyze(sys.argv[1])
