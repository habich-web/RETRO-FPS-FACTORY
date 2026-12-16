# v1.37 — Unified vault/rib clearance (first of three planned upgrades)

Based on the user’s v1.36 screenshot, the roof ribs were found to cross the continuous vaulted soffit: previous rib tops could reach .865, while the soffit ranges from .807 to .849. This creates visible intersections and occlusion artifacts.

- Ribs now use a bounded underside .733–.758 and thickness .041; maximum top .799, below minimum soffit .807.
- Reduced cross-rib lanes from five to three per axis and their width from .130 to .104, improving the silhouette and reducing overhead geometry.
- No changes to navigation, weapons, doors, world generation or pickups.
- Automated source and numeric geometry invariants added.

**Not yet verified:** native Windows compilation, visual output, GPU performance. Existing historical test failures require separate investigation.

Next planned: v1.38 material/light palette coherence; v1.39 monumental chamber composition. No screenshot requested until after these stages.
