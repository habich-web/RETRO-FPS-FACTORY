# v1.78.0 — Architectural integrity and regression protection

The screenshot from v1.77 is the user-confirmed baseline: cathedral arch, tall luminous windows, wall ornament, columns and masonry are visible in gameplay. This is an observation, **not an automated screenshot baseline**.

## Added
- `tools/architectural_integrity_gate.py`: a fast fail-closed source regression gate. It checks ordinary wall depth bias, reset before detailed geometry, preservation of eight architectural calls, OpenGL depth offset balance, roof ownership, roof anchor visibility, ceiling suppression and MSVC-incompatible bearing variable names. Machine-readable report in `reports/architectural_integrity_v178.json`.
- The Windows build script invokes this gate **before CMake and SDL compilation** and refuses to build if any required invariant is broken.
- The Windows automated-tests menu runs the same gate.
- `tests/test_v178_integrity_gate.py` verifies the gate catches intentional deletion of the wall-depth reset, removal of cathedral detailing and reintroduction of ordinary ceilings under roofs.

## Scope and limitations
This release deliberately preserves the working v1.77 geometry. The checks are source-level guards, not proof that every generated map has no overlapping surfaces. A successful Windows compile and visual acceptance still require execution on Windows; no automatic screenshot pixel-comparison is claimed. Existing historical tests are not all guaranteed to pass.
