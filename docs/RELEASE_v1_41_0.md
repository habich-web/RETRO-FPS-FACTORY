# v1.41.0 — Regression transparency and geometry contracts

This is a stabilization build, not a new visual feature.

- Added a current geometry-contract test covering roof ownership, vault mesh, culling restoration, material lighting, sector roof decisions, and absence of reinstated long trusses.
- Updated Windows TEST_ALL source preflight to execute the current test rather than the v1.26 checkpoint.
- Added `tools/run_source_audit.py`, which executes historical source tests and records all failures in `reports/v1_41_source_test_audit.json` without silently rewriting or removing historical tests.
- Older tests rely on exact source comments or historic launcher versions and can fail after legitimate refactors; investigate each separately.
- No new architectural geometry or gameplay changes. Native Windows build and in-game appearance remain unverified.
