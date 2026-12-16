# v2.59.287 — Sloped rib geometry and isolated-boss protection

The room-wide Gothic rib system now renders each curved rib course with independent elevations at its two ends. Previous v2.59.286 geometry flattened each course into a box spanning the height difference, producing stepped, oversized silhouettes. Sixteen sloping courses per rib improve curve continuity. A ceiling boss is emitted only when at least one wall rib exists, avoiding isolated crosses in rooms with no suitable wall. Existing room/door exclusions and A/B visibility switch are retained.

**Verification:** source regression and Python syntax; no native Windows compiler or runtime visual validation performed.
