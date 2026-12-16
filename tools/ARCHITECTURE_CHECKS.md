Architecture integrity checks
=============================

Run `python tools/architectural_integrity_gate.py` in a native C++20 build
environment (or set CXX). The Windows build launcher initializes MSVC first.
`tools/architecture_self_validation.py` runs the same probes and adds release
and capture-target metadata. Neither command needs SDL or a graphics context.

The checks execute:
* production canopy geometry against a recording sink: material, springline,
  profile, containment and winding;
* production facade ownership conditions across room kinds, heights, outdoors,
  neighboring rooms and moving doors;
* production roof fascia against a recording sink: ownership, visibility,
  distance, tile containment and corner overlap;
* shared support and arch geometry for continuous bearings and joints;
* native visibility policy tests, including frustum corners and LOD boundaries;
* native structural continuity tests for curved gallery and vault junctions.

The geometry harness selects production code blocks for compilation. These
selection boundaries are adapters, not passing criteria: missing blocks and
compiler failures fail the gate. Negative controls mutate production geometry
and require an assertion failure rather than a compilation failure.

The old source-pattern tests have been consolidated into executable gate
contracts and geometry negative controls. Historical comments, exact call
counts, whitespace and retired local variable names no longer establish
architectural correctness. The report uses behavior_checks rather than
source_checks in the watchdog; consumers should use behavior_checks_passed.
The integrity report filename remains architectural_integrity_v2500.json for
existing launcher compatibility; its version field uses VERSION.

Coverage limits: these CPU probes do not execute the complete renderScene GL
state machine, tile roof ownership cache, or distant roof submission path.
The retired substring checks for those paths were not behavior evidence and
are not reported as passing checks. Full renderer integration and verified
Windows captures are still needed for those properties and visual approval.
The listed regression seeds are capture targets, not executed seed coverage.

Validation:
  python -m unittest discover -s tests -p test_architectural_integrity_gate_upgrade.py
  python -m unittest discover -s tests -p test_cathedral_behavior_regressions.py
  python tests/test_v2585_architecture_watchdog.py
