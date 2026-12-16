# v1.44.0 — Parallel source audit infrastructure

- Historical test audit now supports bounded concurrency (`--jobs`, 1–8) and per-test timeouts (`--timeout`).
- Results are deterministically sorted and include duration, full per-test status and diagnostic excerpts.
- Audit report path: `reports/v1_44_source_test_audit.json` when a run completes.
- New source-contract test: `tests/test_v144_parallel_audit.py`.
- No renderer or gameplay changes. Historical failures are NOT fixed by this release.
- Environment audit execution did not complete within the available execution window; no successful historical audit is claimed.
- Windows compilation and visual rendering remain unverified.
