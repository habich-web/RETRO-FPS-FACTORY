# Build and release verification (v2.57.8)

`tools/quality_gate.py` returns 0 for fully approved, 1 for failed automated checks, and 2 for checks blocked only by outstanding visual evidence. The build-and-launch menu **does not launch** when automated checks fail. It **does** allow a clearly labeled *unverified development launch* on exit 2 so Windows screenshots and evidence can be gathered. The visual blockers remain BLOCKED in the JSON report.

Version contract reads `VERSION` instead of expecting a hardcoded old release string. Reports are versioned by `VERSION`. Build timing is recorded automatically in `reports/build_timing_latest.json` and historical JSONL. Cache hits must be reported as `CACHED_PASS`, not `PASS`.

Windows compilation, real gameplay visual approval, and measured speedup require user-side testing.
