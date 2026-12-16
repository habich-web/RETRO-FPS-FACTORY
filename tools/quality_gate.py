#!/usr/bin/env python3
"""RETRO FPS FACTORY release quality gate.
Reports source/package/runtime/render-capture status separately; never equates static checks with visual proof.
"""
from pathlib import Path
import json, hashlib, subprocess, sys, shutil, zipfile, time, os
from concurrent.futures import ThreadPoolExecutor, as_completed
import self_maintenance as maintenance

ROOT = Path(__file__).resolve().parents[1]
REPORTS = ROOT / "reports"
LOGS = ROOT / "logs"
REPORTS.mkdir(exist_ok=True)
LOGS.mkdir(exist_ok=True)
results = []
check_timings = {}

def record(name, status, detail=""):
    item = {"check": name, "status": status, "detail": str(detail)}
    results.append(item)
    # Flush progress so the launcher never looks frozen during a long native test.
    print(f'{status:8} {name}', flush=True)

required = [
    "START_HERE.bat", "LAUNCH_GAME.bat", "tools/build_msvc_cmd.bat",
    "tools/commands/BUILD_ONLY.bat", "tools/commands/BUILD_AND_LAUNCH.bat",
    "tools/commands/GENERATE_NEW_GAME.bat", "tools/commands/TEST_ALL.bat",
    "tools/commands/TEST_CATHEDRAL.bat", "generator/build_game.py",
    "tools/architectural_integrity_gate.py", "tools/build_timing.py", "generator/building_blueprint.py", "engine/src/sector_demo.cpp",
    "tests/test_quality_gate_contract.py",
]
missing = [x for x in required if not (ROOT / x).is_file()]
record("release_required_files", "PASS" if not missing else "FAIL", "missing=" + repr(missing))

# Mandatory non-destructive root layout validation for every release gate.
root_check = subprocess.run([sys.executable, str(ROOT / "tools/check_root_layout.py")],
                            cwd=ROOT, capture_output=True, text=True)
record("root_layout", "PASS" if root_check.returncode == 0 else "FAIL",
       (root_check.stdout + root_check.stderr).strip())

# The distributed source archive is normally extracted before building. It is not
# required to remain beside the extracted project, and its name may vary.
archive_candidates = sorted(ROOT.parent.glob("RETRO_FPS_FACTORY_v*_SOURCE*.zip"))
if archive_candidates:
    archive = archive_candidates[-1]
    try:
        with zipfile.ZipFile(archive) as z:
            bad = z.testzip()
        record("source_zip_integrity", "PASS" if bad is None else "FAIL", f"{archive.name}: {bad or 'archive readable'}")
    except Exception as e:
        record("source_zip_integrity", "FAIL", e)
else:
    record("source_zip_integrity", "NOT_VERIFIED", "No source ZIP beside extracted folder; normal for an extracted installation. Required project files are checked separately.")

test_files = [
    ROOT / "tests/test_v259107_portal_safety.py",
    ROOT / "tests/test_v259106_portal_safety.py",
    ROOT / "tests/test_v259105_portal_safety.py",
    ROOT / "tests/test_v259104_portal_safety.py",
    ROOT / "tests/test_v259103_portal_safety.py",
    ROOT / "tests/test_v259102_portal_safety.py",
    ROOT / "tests/test_v259101_portal_safety.py",
    ROOT / "tests/test_v259100_portal_safety.py",
    ROOT / "tests/test_v25999_portal_safety.py",
    ROOT / "tests/test_v25998_portal_safety.py",
    ROOT / "tests/test_v25978_facade.py",
    ROOT / "tests/test_v25979_facade.py",
    ROOT / "tests/test_v25980_facade.py",
    ROOT / "tests/test_v25981_facade.py",
    ROOT / "tests/test_v25982_facade.py",
    ROOT / "tests/test_v25983_facade.py",
    ROOT / "tests/test_v25984_facade.py",
    ROOT / "tests/test_v25985_facade.py",
    ROOT / "tests/test_v25986_facade.py",
    ROOT / "tests/test_v25987_facade.py",
    ROOT / "tests/test_v25977_architecture.py",
    ROOT / "tests/test_v25976_architecture.py",
    ROOT / "tests/test_v25975_architecture.py",
    ROOT / "tests/test_v25974_architecture.py",
    ROOT / "tests/test_v25973_architecture.py",
    ROOT / "tests/test_v25972_architecture.py",
    ROOT / "tests/test_v25971_architecture.py",
    ROOT / "tests/test_v25970_architecture.py",
    ROOT / "tests/test_v25969_architecture.py",
    ROOT / "tests/test_v25968_architecture.py",
    ROOT / "tests/test_v25967_architecture.py",
    ROOT / "tests/test_v25966_architecture.py",
    ROOT / "tests/test_v25965_architecture.py",
    ROOT / "tests/test_v25964_architecture.py",
    ROOT / "tests/test_v25963_architecture.py",
    ROOT / "tests/test_v25962_architecture.py",
    ROOT / "tests/test_v25961_architecture.py",
    ROOT / "tests/test_v25960_architecture.py",
    ROOT / "tests/test_v25959_architecture.py",
    ROOT / "tests/test_v25958_architecture.py",
    ROOT / "tests/test_v25951_one_click.py",
    ROOT / "tests/test_v25950_release_provenance.py",
    ROOT / "tests/test_v25949_release_provenance.py",
    ROOT / "tests/test_v25948_release_provenance.py",
    ROOT / "tests/test_release_package_integrity.py",
    ROOT / "tests/test_quality_gate_contract.py",
    ROOT / "tests/test_release_entrypoints.py",
    ROOT / "tests/test_unified_native_build.py",
    ROOT / "tests/test_v2583_generated_topology.py",
    ROOT / "tests/test_v2584_geometry_contract.py",
    ROOT / "tests/test_v2585_architecture_watchdog.py",
    ROOT / "tests/test_v2586_capture_analysis.py",
    ROOT / "tests/test_v2587_quality_gate_integration.py",
    ROOT / "tests/test_v2588_capture_evidence.py",
    ROOT / "tests/test_v2589_roof_edge_portal.py",
    ROOT / "tests/test_v2590_roof_underlay.py",
    ROOT / "tests/test_v2591_closed_door_architecture.py",
    ROOT / "tests/test_v2592_curved_door_headers.py",
    ROOT / "tests/test_v2593_roof_triangulation.py",
    ROOT / "tests/test_v2594_portal_ownership.py",
    ROOT / "tests/test_v2595_architecture_provenance.py",
    ROOT / "tests/test_v2596_ceiling_ownership.py",
    ROOT / "tests/test_v2597_geometry.py",
    ROOT / "tests/test_v2598_geometry.py",
    ROOT / "tests/test_v2599_geometry.py",
    ROOT / "tests/test_v25910_geometry.py",
    ROOT / "tests/test_v25911_geometry.py",
    ROOT / "tests/test_v25912_portal_fallback.py",
    ROOT / "tests/test_v25913_wall_audit.py",
    ROOT / "tests/test_v25914_wall_provenance.py",
    ROOT / "tests/test_v25915_cathedral_audit.py",
    ROOT / "tests/test_v25916_automatic_cathedral_capture.py",
    ROOT / "tests/test_v25917_portal_candidate_ranking.py",
    ROOT / "tests/test_v25920_root_layout.py",
    ROOT / "tests/test_v25923_primitive_csv.py",
    ROOT / "tests/test_v25925_report_package.py",
    ROOT / "tests/test_v25926_primitive_provenance.py",
    ROOT / "tests/test_v25927_doorway_geometry.py",
    ROOT / "tests/test_v25930_wall_state.py",
    ROOT / "tests/test_v25931_slab_audit.py",
    ROOT / "tests/test_v25932_multiview.py",
    ROOT / "tests/test_v25941_visual_geometry.py",
    ROOT / "tests/test_v25942_renderer_scope.py",
    ROOT / "tests/test_v25943_fast_pipeline.py",
    ROOT / "tests/test_v25940_visual_geometry.py",
    ROOT / "tests/test_v25939_visual_geometry.py",
    ROOT / "tests/test_v259279_wall_bay.py",
]
# Keep a single execution/report per unique test; duplicate entries previously
# produced confusing cached PASS rows without increasing coverage.
test_files=list(dict.fromkeys(test_files + [ROOT / "tests/test_v259283_cache_resilience.py"]))
# v2.59.273: Compute the conservative all-source fingerprint ONCE per gate.
# Previously it was recomputed for every Python test (~94 complete directory
# walks and file-content hash passes), even though the inputs were identical.
# Retain exactly the same invalidation scope and per-test result statuses.
source_fingerprint_start = time.perf_counter()
shared_inputs = [str(p.relative_to(ROOT)) for base in ("tests", "tools", "engine", "generator")
                 for p in (ROOT/base).rglob("*") if p.is_file() and p.suffix in (".py", ".cpp", ".hpp", ".h", ".bat")]
shared_inputs += ["START_HERE.bat", "CMakeLists.txt"]
shared_fingerprint = maintenance.digest(shared_inputs, sys.version)
check_timings["python_cache_fingerprint"] = round(time.perf_counter()-source_fingerprint_start, 3)
python_tests_start = time.perf_counter()
# Execute independent source-contract checks in bounded parallel subprocesses.
# Cache reads/writes and reporting remain on the main thread, so cache metadata
# cannot be corrupted by concurrent writers and reports stay deterministic.
# Set RFF_PY_TEST_WORKERS=1 to troubleshoot a suspected test interaction.
try:
    python_workers = max(1, min(4, int(os.environ.get("RFF_PY_TEST_WORKERS", "4"))))
except ValueError:
    python_workers = 4
check_timings["python_test_workers"] = python_workers

def execute_python_test(test):
    py = shutil.which("py")
    cmd = ([py, "-3", str(test)] if py else [sys.executable, str(test)])
    run = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    return ("PASS" if run.returncode == 0 else "FAIL", (run.stdout + run.stderr).strip())

pending = {}
with ThreadPoolExecutor(max_workers=python_workers) as pool:
    for test in test_files:
        if test.exists() and not maintenance.previous("test:" + test.name, shared_fingerprint):
            pending[test] = pool.submit(execute_python_test, test)
    # Emit results in their original order and retain the existing cache contract.
    for test in test_files:
        name = "test:" + test.name
        if not test.exists():
            record(name, "BLOCKED", "test file missing")
        elif test not in pending:
            record(name, "CACHED_PASS", "Previous successful test; inputs unchanged")
        else:
            try:
                status, detail = pending[test].result()
            except Exception as exc:
                status, detail = "FAIL", "Python test execution exception: " + repr(exc)
            (LOGS / (test.stem + ".log")).write_text(detail + "\n", encoding="utf-8")
            maintenance.store(name, shared_fingerprint, status)
            record(name, status, detail[-1600:])
check_timings["python_test_suite"] = round(time.perf_counter()-python_tests_start, 3)

# Run the architectural watchdog on every release. This deliberately does not
# use the generic test cache: known visual regressions must remain visible.
watchdog = subprocess.run([sys.executable, str(ROOT / "tools/architecture_self_validation.py")],
                          cwd=ROOT, capture_output=True, text=True)
record("architecture_structural_watchdog", "PASS" if watchdog.returncode == 0 else "FAIL",
       (watchdog.stdout + watchdog.stderr)[-1800:])
record("architecture_known_visual_defects", "BLOCKED",
       "Missing door, ceiling gap, white slabs reported in gameplay; fresh matched Windows captures and visual checks required.")

# Preserve the existing native C++ regression suite on Windows; do not pretend it ran elsewhere.
if os.name == "nt":
    cpp_inputs = [str(p.relative_to(ROOT)) for base in ("engine", "tests", "tools")
                  for p in (ROOT/base).rglob("*") if p.is_file() and p.suffix in (".cpp", ".h", ".hpp", ".bat", ".py")]
    cpp_inputs += ["CMakeLists.txt"]
    cpp_fingerprint = maintenance.digest(cpp_inputs, os.environ.get("VSCMD_VER", "") + sys.version)
    cpp_cached = maintenance.previous("native_cpp_regression_suite", cpp_fingerprint)
    cpp_log = LOGS / "cpp_tests_build.txt"
    print("RUNNING full native C++ regression suite using the existing engine build; output is captured to logs/cpp_tests_build.txt", flush=True)
    cpp_start = time.perf_counter()
    if cpp_cached:
        record("native_cpp_regression_suite", "CACHED_PASS", "Inputs unchanged since successful native regression run")
    else:
        run = subprocess.run(["cmd", "/c", str(ROOT / "tools/test_msvc_cmd.bat")],
                             cwd=ROOT, capture_output=True, text=True, timeout=1800)
        cpp_detail = (run.stdout + run.stderr).strip()
        cpp_log.write_text(cpp_detail + "\n", encoding="utf-8")
        status = "PASS" if run.returncode == 0 else "FAIL"
        maintenance.store("native_cpp_regression_suite", cpp_fingerprint, status)
        record("native_cpp_regression_suite", status, f"exit={run.returncode}; " + cpp_detail[-1400:])
    check_timings["native_cpp_regression_suite"] = round(time.perf_counter()-cpp_start, 3)
else:
    record("native_cpp_regression_suite", "BLOCKED", "MSVC test suite requires Windows; not run in this environment.")

exe = ROOT / "dist/RetroFPS/retro_fps_sector_demo.exe"
if not exe.exists():
    # Some historical layouts build under another folder; never guess an executable path.
    candidates = list((ROOT / "dist").rglob("retro_fps_sector_demo.exe")) if (ROOT / "dist").exists() else []
    exe = candidates[0] if candidates else exe

if exe.exists():
    seed_start = time.perf_counter()
    seeds = [18484, 24001, 65123, 98317, 125829]
    def validate_seed(seed):
        run = subprocess.run([str(exe), "--seed", str(seed), "--validate"],
                             cwd=exe.parent, capture_output=True, text=True, timeout=60)
        return {"seed": seed, "exit_code": run.returncode,
                "output": (run.stdout + run.stderr).strip()[-1000:]}
    # Independent deterministic validations run concurrently; retain seed order
    # and the exact same pass/fail criteria in the release report.
    with ThreadPoolExecutor(max_workers=3) as seed_pool:
        seed_results = list(seed_pool.map(validate_seed, seeds))
    seed_ok = all(x["exit_code"] == 0 for x in seed_results)
    record("seeded_world_generation", "PASS" if seed_ok else "FAIL", json.dumps(seed_results))
    check_timings["seeded_world_generation"] = round(time.perf_counter()-seed_start, 3)
    capture_start = time.perf_counter()
    # Generate a first-frame screenshot artifact. This is a capture smoke test, not semantic visual approval.
    capture = REPORTS / "quality_gate_first_frame.bmp"
    run = subprocess.run([str(exe), "--seed", "18484", "--capture", str(capture)],
                         cwd=exe.parent, capture_output=True, text=True, timeout=90)
    cap_ok = run.returncode == 0 and capture.exists() and capture.stat().st_size > 54
    record("first_frame_render_capture", "PASS" if cap_ok else "FAIL",
           (run.stdout + run.stderr).strip() + (f"; bytes={capture.stat().st_size}" if capture.exists() else "; capture file absent"))
    check_timings["first_frame_render_capture"] = round(time.perf_counter()-capture_start, 3)
else:
    record("seeded_world_generation", "BLOCKED", "Build the Windows runtime to enable executable validation.")
    record("first_frame_render_capture", "BLOCKED", "Requires the built SDL3/OpenGL executable and a working display session.")

# v2.58.7: collect deterministic image evidence automatically. This check
# does not assert that the white slab or ceiling seam is visually correct.
if exe.exists():
    from architecture_capture_evidence import collect
    evidence_start=time.perf_counter()
    evidence=collect(exe)
    record('multi_seed_architecture_capture', 'PASS' if evidence['captured']==len(evidence['entries']) else 'BLOCKED',
           f"Captured {evidence['captured']}/{len(evidence['entries'])} seeded frames; failures: " + '; '.join(f"seed {entry['seed']}: {entry.get('reason','unknown')}" for entry in evidence['entries'] if entry['status']!='CAPTURED')[:1200])
    check_timings['multi_seed_architecture_capture']=round(time.perf_counter()-evidence_start,3)
else:
    record('multi_seed_architecture_capture','BLOCKED','No compiled Windows executable for seeded frame evidence')

# Automatic, diagnostic-only image scan. Never substitutes for a matched visual baseline.
from white_slab_capture_audit import collect as collect_slab_audit
slab_captures = sorted(REPORTS.glob('quality_gate_first_frame.bmp'))
slab_captures += sorted(REPORTS.glob('cathedral_first_frame_seed*.bmp'))
if slab_captures:
    slab_data = collect_slab_audit(slab_captures, REPORTS / 'white_slab_capture_audit.json')
    record('white_slab_capture_diagnostic', 'PASS',
           f"Analyzed {len(slab_data['captures'])} BMP captures; heuristic only, not visual approval")
else:
    record('white_slab_capture_diagnostic', 'BLOCKED', 'No fresh BMP capture available')

# Pixel comparison is enabled when an approved capture of the exact decorated-wall/door scene exists.
# No baseline is fabricated: absence is explicitly BLOCKED, not silently treated as a pass.
reference = ROOT / "tests/reference/door_decorated_wall.bmp"
if reference.exists():
    capture = REPORTS / "quality_gate_first_frame.bmp"
    if capture.exists():
        record("approved_visual_reference", "BLOCKED", "Reference exists, but exact camera/scene alignment and pixel-diff adapter must be configured before comparisons are authoritative.")
    else:
        record("approved_visual_reference", "BLOCKED", "Reference exists but no fresh capture was produced.")
else:
    record("approved_visual_reference", "BLOCKED", "No approved reference capture for the exact decorated-wall-with-door scene is bundled yet.")

failed = [x for x in results if x["status"] == "FAIL"]
blocked = [x for x in results if x["status"] == "BLOCKED"]
report = {
    "release": (ROOT / "VERSION").read_text(encoding="utf-8").strip(),
    "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
    "summary": {
        "passed": sum(x["status"] == "PASS" for x in results),
        "cached_passed": sum(x["status"] == "CACHED_PASS" for x in results),
        "failed": len(failed),
        "blocked": len(blocked),
        "not_verified": sum(x["status"] == "NOT_VERIFIED" for x in results),
    },
    "checks": results,
    "check_timings_seconds": check_timings,
    "interpretation": "Static and runtime checks are distinct. A captured frame is evidence of rendering only, not proof that every architectural defect is absent."
}
out = REPORTS / f"quality_gate_v{report['release'].replace('.', '_')}.json"
out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
for item in results:
    print(f'{item["status"]:8} {item["check"]}: {item["detail"][:220]}')
print("REPORT", out)
print("SUMMARY", json.dumps(report["summary"]))
# A missing visual baseline is a documented verification limitation, not a
# compilation or automated-test failure. Never promote it to PASS.
maintenance.cleanup()
# Exit 1 means automated failure; exit 2 means all executable checks passed,
# but visual approval is still blocked. Never promote blocked checks to PASS.
sys.exit(1 if failed else (2 if blocked else 0))
