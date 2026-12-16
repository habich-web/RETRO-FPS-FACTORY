# v2.59.292 — Cathedral vault visibility correction

The v2.59.290 A/B test showed less than 0.4% changed pixels in upward views. The previous vault crown sat only 0.19 world units beneath the opaque room ceiling, risking near-total occlusion. This update lowers the crown to 0.72 below the ceiling and keeps transverse ridges beneath the same crown plane. Rooms without 4.15 units of headroom are excluded to avoid low-hanging geometry. Existing door and ownership checks are retained. New diagnostics report headroom rejections and eligible roof-cleared rooms.

This is a geometry-visibility hypothesis, **not a verified Windows graphical improvement**. Re-run Windows A/B to confirm screen-space change and check for obstruction.
