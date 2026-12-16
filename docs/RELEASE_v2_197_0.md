# v2.197.0 — Vault course robustness batch (partial milestone)

Changes:
- Guard sloped vault course generation against invalid/narrow half widths.
- Introduce deterministic restrained stone tone variation per course.
- Bound transverse mortar seam length to 12 mm and keep its footprint clear of projecting arrises.
- Update prior source contract test for the new bounded seam calculation.

Verification: source contract tests passed; Windows compilation and gameplay appearance unverified. This is not the requested 25x batch; further integration remains.
