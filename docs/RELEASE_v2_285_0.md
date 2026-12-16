# v2.285.0 — Safe adaptive vault recovery

The v2.284 convex-fan fallback now rejects crossing non-adjacent boundary segments before adding ceiling triangles. This guards against self-intersecting remaining rings producing stray slabs. This is a targeted safety correction; it does not prove the captured ceiling gaps are fixed. Windows compilation and rendering remain unverified.
