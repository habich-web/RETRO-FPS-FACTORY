# v1.82 — Architectural visibility investigation and release protection

**This is a diagnostic release, not a claimed visual fix.**

F8 toggles architectural geometry wireframe (drawn with depth testing disabled) to show whether the existing architecture is submitted to OpenGL, even if a wall hides it. F9 toggles base opaque wall backing off while leaving architectural features and the rest of the world. Press the same key to restore normal view. The diagnostic never modifies the map or saves.

Capture the same view in normal, F8, and F9 modes. If F8 shows detailed architecture but normal does not, depth/occlusion is implicated. If F9 exposes detail, backing walls are involved. If neither exposes details, placement or GL geometry submission needs inspection.

Source gate now checks diagnostic wiring and the approved renderer fingerprint. This does NOT validate Windows compilation or gameplay rendering.
