# v2.59.319 — mixed Gothic vault / flat ceiling upper-band correction

Fixes a plausible open upper band at a mixed Gothic vault / ordinary ceiling portal: the masonry spandrel now begins at the lower of the vault springline and ordinary ceiling rather than always at the vault springline. The high edge remains at the higher ceiling. This is a renderer geometry change, not a verified visual fix.

Scope: indoor reciprocal portals, single-owner seam, existing door openings and vault/vault behavior preserved. Prior v2.59.317 unequal-height ordinary-room masonry and v2.59.318 seam overlap retained.

Testing: source-level regressions and ZIP integrity; Windows compilation and visual effectiveness require user runtime verification. For faster workflow, launch cathedral interactively (menu 7) and share a single screenshot; full A/B reserved for later milestone.
