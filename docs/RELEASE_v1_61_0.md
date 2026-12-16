# v1.61.0 — Deterministic cathedral stone material variation

The monumental cathedral stone color helper now uses a chamber-seeded xorshift sequence to apply a bounded 0.955–1.045 brightness factor to successive masonry pieces. This reduces identical flat shading without changing stone family, geometry, level generation, collision, weapons, enemies, or lighting time behavior. Variation is deterministic for the same chamber and palette.

Source-level contract test and ZIP integrity verified. Full regression suite, Windows compilation, visual quality and performance remain unverified.
