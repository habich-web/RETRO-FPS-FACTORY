# v1.02.0 — Architectural Silhouette and Upper Gallery Visibility

The previous arcade apex sat only 0.18 units below the vault springline, while the upper gallery began 0.32 units above the apex and ended 0.34 units below springline. Thus the gallery condition was mathematically impossible.

This release moves the arcade crown and shoulder down using shared `cathedral_geometry.hpp` functions, creating actual vertical room for the clerestory. It also aligns the local wall-arch heights with the shared profile. This affects decorative architecture only; portals, doors and collision were not modified.

Native tests cover room heights 6–14 and gallery clearance. Complete SDL3/OpenGL game compilation and Windows runtime appearance remain unverified.
