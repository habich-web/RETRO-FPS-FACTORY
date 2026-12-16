# v2.59.292 — perimeter-ordered cathedral ribs

The Gothic vault spring points are now sorted in actual polar perimeter order before transverse arches are generated. This prevents incorrect adjacency and crossing spans caused by room-wall iteration order and additional bay stations. Near-duplicate spring positions are suppressed, and ceiling bosses remain below the crown rather than piercing the roof plane. Perimeter link counts are included in runtime diagnostics.

**Scope:** structural connectivity fix, not a verified roof-hole fix. Native Windows compilation and gameplay visual acceptance remain pending.
