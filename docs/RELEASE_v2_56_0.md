# v2.56.0 — Door-aware cathedral ornament culling

- Cathedral architecture now receives the actual door records and skips both solid-wall ornament passes for door boundaries, including closed portals whose neighbor field is -1.
- Reciprocal room/wall indices are checked to protect both faces of the doorway.
- Added `tests/test_v256_door_ornament.py` source regression test.
- Static regression test: PASS. Native Windows compilation, runtime screenshots and white-slab resolution: NOT VERIFIED.
- Next: build on Windows and inspect sustained gameplay at the known cathedral-door reproduction point, including F8/F9 diagnostics.
