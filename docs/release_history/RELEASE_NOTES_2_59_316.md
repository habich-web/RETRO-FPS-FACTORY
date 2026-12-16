# v2.59.318 — Screen-pixel triangle coverage diagnostic

The roof-ray probe now intersects each depth-clear pixel ray with the two triangles of each actually submitted wallQuad on the first blocked boundary. Reports triangle hit count, signed facing, and nearest ray distance. This distinguishes wall-band overlap from actual triangle footprint overlap. CPU-side diagnostic only; GPU clipping, culling and depth writes are not directly verified. No normal gameplay geometry changed. Windows compilation and visual fix require external verification.
