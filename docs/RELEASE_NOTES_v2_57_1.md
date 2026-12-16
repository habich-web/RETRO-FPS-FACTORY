# v2.57.0 — Architectural self-validation foundation

- New source-level structural watchdog for portals, roof ownership, vault eligibility, and decoration/door relationships.
- Quality gate runs watchdog every time, records persistent known visual defects as BLOCKED rather than PASS.
- Fixed regression seeds and persistent open-defect ledger.
- Safe self-maintenance and all previous rendering/architecture code preserved.

**Not implemented yet:** real mesh-space overlap/gap detection, automatic mesh repair, matched camera screenshot comparisons. **Do not claim** door, gap, or slab defects are fixed. Windows compilation and runtime not tested in this environment.

## v2.57.1 Root Folder Governance
- Moved README and release notes to docs/.
- Enforced a release-blocking root allowlist without deleting unknown files.
- Preserved CMakeLists.txt and LAUNCH_GAME.bat in root for compatibility.
- Added root contract tests and packaging checks.
