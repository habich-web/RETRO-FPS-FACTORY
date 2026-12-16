# RETRO FPS FACTORY v2.59.279 — Gothic wall-bay integration

## Changes
- Prefer substantial portal-free room wall bays for Gothic assembly placement, including reciprocal portal ownership checks.
- Reject rooms without a qualifying wall bay; retain existing wall, doorway, ceiling, decoration, and center sightline clearance checks.
- Replace single smooth support shafts with five individual recessed stone courses per pier, creating visible masonry joints without extending the validated footprint.
- Preserve deterministic A/B placement, procedural room generation, existing gameplay, and fast build/test workflow.
- Add a dedicated source regression for wall-bay selection and material articulation, registered in the quality gate.

## Validation
- Local Python source regressions and syntax checks completed.
- Native Windows C++ build, runtime visibility, and release visual approval remain **not verified**. The new wall-selection filter may reduce accepted assemblies; measure via automatic option A before claiming an improvement.
