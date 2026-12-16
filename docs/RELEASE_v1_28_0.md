# v1.28.0 — Overlapping roof exclusion

Source-level fix: enforce full-footprint priority of 9x9, 7x7 and 5x5 roof compositions. A smaller chamber's anchor is not sufficient to authorize drawing when a larger roof owns any of its tiles. Shared eligibility helper and anchor-only rendering prevent cross-size intersections. No intentional collision, combat, door or audio changes.

Limitation: This conservative exclusion can leave some overlapping small-room areas with only the base ceiling. It does not fix every possible dark triangle or guarantee graphical improvement. Native Windows compilation and visual validation pending.
