# v0.83.0 — Cathedral Geometry Consolidation (phase 1)

Based on v0.82.0. Removed the obsolete v0.68 crossing-rib pass that intersected the newer canopy. Expanded canopy coverage from 86% to 97% of each rectangular bounding-box span, refined curvature, increased tessellation to 16×16, and reduced the thickness and offset of overlapping groin and transverse ribs.

**Limitations:** This is not yet a complete column-to-vault architectural topology replacement. No runtime screenshots, Windows builds or lighting accuracy have been verified. The static geometry test checks numerical seams and source invariants, not GPU draw order or collision.
