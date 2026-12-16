# v2.224.0 — Deterministic roof surface fitting

The cathedral soffit is now rendered as explicit triangles, avoiding unspecified triangulation of nonplanar OpenGL quads. Primary Gothic rib clearance sampling uses the exact same diagonal split and piecewise-planar interpolation as the roof triangles. Removed unused analytical surfaceAt lambda. Decorative geometry only; collision unchanged.

This source-level fix has not been visually verified on Windows.
