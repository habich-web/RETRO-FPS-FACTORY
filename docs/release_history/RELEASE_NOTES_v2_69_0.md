# v2.69.0 — Cathedral material ownership and transitional bay cleanup

- Room-scoped Gothic masonry material ownership: all ordinary masonry wall quads in indoor cathedral room kinds 72–79 now use the deterministic dressed-basalt atlas, not seed-dependent industrial wall atlases. Explicit metal (material 7) remains metal.
- Cathedral adjacency guard: industrial luminous monumental bays are suppressed in rooms sharing a portal with cathedral kinds 72–79. Prevents bright factory bars appearing through Gothic doorways without changing the other procedural themes elsewhere.
- Cathedral planar ceiling material ownership retained from v2.68.0, with a shared room-kind predicate to avoid drift.
- New static regression test for masonry material ownership and adjacency.

This is a material/transition correction, not a verified fix for all roof gaps, green geometry or portals. No Windows runtime available in this environment; capture and visual verification remain pending.
