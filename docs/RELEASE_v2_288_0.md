# v2.288.0 — Planar ear diagonal guard

Planar floor/ceiling triangulation now checks whether a proposed ear diagonal crosses a nonadjacent polygon boundary. This avoids creating invalid slabs when procedural portal splitting leaves concave boundaries. Existing convex fallback and diagnostics remain unchanged.

Windows compilation and actual gameplay appearance are not verified in this environment.
