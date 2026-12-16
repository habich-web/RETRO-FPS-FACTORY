# 2.59.298 — Roof contract regression repair

- Updated the structural watchdog to recognize footprint-based roof culling, replacing obsolete roofReach token matching.
- Updated roof underlay test to assert four-corner height sampling and shared near/far backing helper instead of obsolete fixed-height vertices.
- Added fail-closed tests for missing footprint guard, missing backing call and missing corner sampling.
- Renderer and gameplay source intentionally unchanged; dark gaps remain unverified.
