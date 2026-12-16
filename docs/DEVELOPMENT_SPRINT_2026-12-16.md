# FPS quality workstream

Scope: renderer and cathedral geometry; no gameplay regressions.

1. Capture baseline CMake/CTest on Windows and preserve logs.
2. Fix roof/wall junctions, vault-support ownership and cathedral openings without hiding architecture.
3. Add regression assertions for diagnostic wall backing, roof anchor culling, and architectural visibility.
4. Measure draw calls and 30-second gameplay FPS before/after on the same scene.
5. Require passing tests and visual evidence before merge; report BLOCKED when Windows/GPU verification is unavailable.

Agent roles: renderer/graphics, procedural architecture, gameplay/performance/testing. Do not disable antivirus.
