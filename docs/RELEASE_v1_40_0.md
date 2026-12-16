# v1.40.0 — Roof ownership optimization and test audit

- Replaced candidate-center scanning in `dominantRoofFootprint` with exact grid-aligned anchor lookup for 9, 7 and 5 tile roof footprints.
- Kept size priority, eligibility requirements, rendering geometry, collision and procedural generation unchanged.
- Updated launcher release label.
- Added exhaustive Python equivalence test over synthetic layouts and boundary cases.
- Test audit distinguishes historical brittle assertions from unresolved failures; does not claim full historical pass.
- Windows native compilation and visual quality are not verified here.
