"""Evidence-based cathedral capture gate. Run: python tools/cathedral_capture_gate.py CAPTURE.zip"""
import json, sys, zipfile
from pathlib import Path

def assess(path):
    with zipfile.ZipFile(path) as archive:
        corrupt=archive.testzip()
        if corrupt: raise ValueError("Corrupt ZIP member: "+corrupt)
        def read(name):
            return json.loads(archive.read("cathedral_visual/"+name))
        gate=read("cathedral_release_gate.json")
        owner=read("cathedral_green_owner_attribution.json")
        flat=read("cathedral_flat_wall_comparison.json")
        expected=gate.get("views_expected",0)
        captured=gate.get("views_captured",0)
        views=owner.get("views",[])
        checks={
            "capture_complete": expected>0 and captured==expected,
            "no_capture_warnings": not gate.get("warnings"),
            "green_owner_data_present": bool(views),
            "flat_wall_probe_present": "changed_percent" in flat,
        }
        # A capture cannot prove aesthetic quality or real gameplay visibility.
        return {"version":"2.404.0","capture":str(path),"checks":checks,
                "measurements":{"views_captured":captured,"views_expected":expected,
                    "mean_green_percent":gate.get("mean_green_percent"),
                    "worst_green_view":gate.get("worst_green_view"),
                    "flat_wall_changed_percent":flat.get("changed_percent"),
                    "owner_views":len(views)},
                "visual_quality":"NOT_VERIFIED",
                "release_ready":False,
                "reason":"Windows gameplay visual review and build verification remain necessary."}

def main():
    if len(sys.argv)!=2:
        print("Usage: python tools/cathedral_capture_gate.py CAPTURE.zip")
        return 2
    try: result=assess(Path(sys.argv[1]))
    except (OSError,KeyError,ValueError,zipfile.BadZipFile) as exc:
        print(json.dumps({"status":"ERROR","detail":str(exc)},indent=2))
        return 2
    print(json.dumps(result,indent=2))
    return 0 if all(result["checks"].values()) else 1

if __name__=="__main__":sys.exit(main())
