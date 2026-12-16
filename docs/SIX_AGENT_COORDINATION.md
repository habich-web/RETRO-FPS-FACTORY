# Six-agent development coordination

This document describes six independent workstreams. GitHub Actions runs builds/tests; it does **not** itself run six AI coding agents. A persistent coding runner must be connected separately.

| Agent | Scope | Verification |
|---|---|---|
| 1. Architecture | Cathedral openings, roof joins, vault supports | Architecture regression tests and screenshots |
| 2. Renderer | Geometry submission, visibility and OpenGL state | Rendering tests and performance counters |
| 3. Gameplay | Weapons, enemies, controls and HUD | Gameplay tests and smoke checks |
| 4. Procedural generation | Map themes, layout integrity and pickups | Deterministic seeded tests |
| 5. Build and packaging | Windows launcher, CMake, HTML preview and clean ZIP | Windows CI, artifact checks |
| 6. QA/integration | Test coverage, FPS benchmark, visual evidence and PR review | PASS/FAIL/BLOCKED/NOT VERIFIED report |

## Coordination rules
- Start each task from a dedicated branch. Never edit the same file concurrently across agents.
- Integrate through pull requests; never force-push main.
- Keep antivirus enabled. Do not install tools or restart the user's computer without consent.
- Every PR documents changed files, tests actually run, evidence, and known limitations.
- Avoid treating a green build as proof that gameplay visuals or FPS are correct.
- Reference issue #1 for the work queue.
- Codex usage limits are separate from GitHub Actions. Do not assume six agents are running merely because this document or CI exists.

## First activation checklist
1. Configure an authorized persistent agent runner with repository access.
2. Assign six distinct task branches/workspaces and bound their runtime/budget.
3. Enable scheduled or event-driven triggering in the runner, with a stop switch.
4. Verify a single trial PR and its Windows CI results before scaling to six agents.
