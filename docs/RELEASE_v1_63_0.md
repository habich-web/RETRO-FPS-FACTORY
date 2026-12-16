# v1.63.0 — Restore stained-glass and lantern tint after v1.62 shading

**Root cause:** The v1.62 `stoneBox` function emits six per-face colors from cached `stoneR/G/B`. Earlier cathedral features set `glColor3f` directly before calling `stoneBox`, so their amber/blue stained glass and lanterns and several colored arcade elements inherited stale stone color instead. This release introduces `setBoxTint` to update the cached base color and replaces eight affected call sites. Per-vertex vault and mortar coloring remain unchanged; six-face directional shading remains active. No gameplay or geometry change intended.

**Verification:** focused source-contract test, ZIP integrity. Windows compilation, actual visual quality, and full historical regression tests are not verified. A source-contract test cannot validate pixel output.
