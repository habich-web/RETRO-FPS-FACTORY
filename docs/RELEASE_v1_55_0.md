# v1.55.0 — Roof ownership fallback

A roof footprint was previously treated as occupying its tiles even when `canDrawRoofAt` rejected the complete roof (because another size had priority in part of the footprint). Those tiles skipped the local ceiling path, potentially exposing dark voids. `drawnRoofFootprintForTile` now checks both dominant footprint and assembly eligibility before suppressing local ceiling rendering. Complete roofs are emitted once at the aligned anchor. No changes to combat, maps, or doors.

Verification: focused source-contract test and archive integrity. Actual Windows compilation and visual effect remain unverified. Historical tests that assert previous renderer text may need updates; no test results are hidden.
