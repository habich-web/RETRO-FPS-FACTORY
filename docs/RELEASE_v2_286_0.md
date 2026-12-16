# v2.286.0 — Planar floor triangulation repair

- Exclude strictly interior points only when rejecting floor/planar ceiling ears. Portal-split vertices lying exactly on a triangle edge no longer block every ear.
- Reject degenerate final triangles and log `PLANAR_SURFACE_DEGENERATE`.
- This is a source-level repair; Windows gameplay and the source of green geometry are not verified.
