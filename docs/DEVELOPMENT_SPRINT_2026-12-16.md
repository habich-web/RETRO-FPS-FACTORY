# FPS quality workstream

Scope: renderer and cathedral geometry; no gameplay regressions.

1. Capture baseline CMake/CTest on Windows and preserve logs.
2. Fix roof/wall junctions, vault-support ownership and cathedral openings without hiding architecture.
3. Add regression assertions for diagnostic wall backing, roof anchor culling, and architectural visibility.
4. Measure draw calls and 30-second gameplay FPS before/after on the same scene.
5. Require passing tests and visual evidence before merge; report BLOCKED when Windows/GPU verification is unavailable.

Agent roles: renderer/graphics, procedural architecture, gameplay/performance/testing. Do not disable antivirus.

## 2026-12-17 — vault profile and benchmark validation
- Baseline d8b2510: five latest push CI runs successful.
- Ported issue #7 improvements to this branch: exact springline fast paths, multiplication for sixth power, dense geometry regression; elapsed-time FPS and invalid sample rejection with Python regression tests.
- New CI and actual gameplay visuals/FPS: not verified at commit time. No measured speedup claimed.
- Next: inspect CI for this commit, then verify roof/portal junctions in actual capture and compare benchmark evidence.

## 2026-12-18 — nested arcade relief
- Increase inner arcade projection from .115 to .135; retain existing span, spring and rise and capital overlap bound. Add regression for depth and bearing.
- Windows tests and eight matching camera views against main required; not yet verified. Next: inspect actual doorway clearance and wall/vault junctions before merge. No FPS claim.
