"""Analyze recorded immediate-mode architectural polygons; candidates are not visual proof."""
import argparse
import csv
import json
from pathlib import Path


def analyze(path):
    counts = {"quad": 0, "triangle": 0}
    candidates = []
    invalid = 0
    missing_room = 0
    pass_counts = {}
    room_roof_counts = {}
    with open(path, newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            try:
                kind = row["primitive"]
                if kind not in counts:
                    raise ValueError("invalid primitive")
                values = [float(row[k]) for k in ("min_x", "max_x", "min_y", "max_y", "min_z", "max_z")]
                if any(not __import__('math').isfinite(v) for v in values):
                    raise ValueError("nonfinite coordinate")
                x0, x1, y0, y1, z0, z1 = values
                if x1 < x0 or y1 < y0 or z1 < z0:
                    raise ValueError("inverted bounds")
                counts[kind] += 1
                room = int(row["room"])
                if room < 0:
                    missing_room += 1
                render_pass = row.get("render_pass", "legacy_unknown")
                pass_counts[render_pass] = pass_counts.get(render_pass, 0) + 1
                if render_pass == "vault_roof_geometry":
                    room_roof_counts[str(room)] = room_roof_counts.get(str(room), 0) + 1
                horizontal = max(x1-x0, y1-y0)
                vertical = z1-z0
                if horizontal >= 2 and vertical >= 2.5:
                    candidates.append({"room": row["room"], "render_pass": render_pass, "primitive": kind,
                                       "horizontal_span": round(horizontal, 3),
                                       "vertical_span": round(vertical, 3),
                                       "bounds": values})
            except (ValueError, KeyError, TypeError):
                invalid += 1
    candidates.sort(key=lambda c: c["horizontal_span"] * c["vertical_span"], reverse=True)
    return {"status": "DIAGNOSTIC_ONLY_NOT_VISUAL_VERIFICATION", "primitive_counts": counts,
            "invalid_rows": invalid, "unattributed_primitive_count": missing_room,
            "render_pass_counts": pass_counts, "vault_roof_primitives_by_room": room_roof_counts, "large_primitive_candidate_count": len(candidates),
            "large_primitive_candidates": candidates[:80],
            "limitations": "Records GL_QUADS/GL_TRIANGLES submitted via v(); not all glVertex3d calls, GPU visibility, screen-space occlusion, or proof of a defect."}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = analyze(args.csv)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PRIMITIVE_AUDIT", report["primitive_counts"], "large_candidates=", report["large_primitive_candidate_count"])

if __name__ == "__main__":
    main()
