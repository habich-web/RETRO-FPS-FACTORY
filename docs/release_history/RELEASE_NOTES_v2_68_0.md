# v2.68.0 — Cathedral ceiling vertex material repair

The v2.67 ceiling color assignment was ineffective: `litWallVertex` reset `glColor3f` for each submitted vertex. v2.68 applies warm stone RGB at the actual vertex emission site. All vaulted-family cathedral rooms 72–79 now select the same basalt ceiling atlas for any remaining planar ceilings, rather than the potentially green factory ceiling atlas. Explicitly restores texturing for the surface. No changes to curved vault geometry, collision, doors, or gameplay.

## Limits
Static source regressions can run here, but Windows SDL3/OpenGL compilation and visual correctness require a Windows capture. The green portal geometry and triangular roof openings are not claimed fixed.
