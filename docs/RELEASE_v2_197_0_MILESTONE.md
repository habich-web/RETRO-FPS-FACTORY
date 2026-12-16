# v2.197.0 — Geometry safety milestone candidate

This is a **limited source-level hardening release**, not the requested 25x visual upgrade. The 25-point regression gate checks source invariants; it does not represent 25 new features or guarantee Windows rendering.

Changes relative to the supplied v2.197.0 partial checkpoint:
- Reject nonfinite rib segment lengths and widths.
- Reject overwide rib sections (>2 units) and extreme segment slopes.
- Bound carved joint lengths to 8% of each rib segment.
- Bound mortar seam fractions explicitly.
- Add 25 named source assertions for architectural geometry safeguards.

Known limitations: no native Windows compilation, no gameplay screenshot, no runtime geometry inspection. Earlier version-number-specific tests can fail when run against newer versions.
