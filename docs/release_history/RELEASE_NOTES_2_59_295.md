# v2.59.295 — roof footprint visibility and coverage diagnostics

Replaced the previous roof-anchor center-distance plus circumscribed-radius test with a direct player-to-square-footprint closest-point test for 5×5, 7×7, and 9×9 owned roofs. Distant backing and the complete roof mesh now use the same exact footprint predicate. This avoids overly broad center-radius culling and makes the decision independent of which tile is visited. Existing in-range geometry, doors, collision and HUD remain unchanged.

This is a renderer visibility correction, **not proof that dark ceiling gaps are fixed**. A Windows A/B capture is required for visual acceptance.
