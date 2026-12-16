# v2.63.0 — Gothic Structural Diagnostics and Junction Coverage

- Fixed a concrete asymmetry in the curved roof seam renderer: when a joint was subdivided because its midpoint deviated from the linear edge, its reverse-facing depth-writing skin was skipped. Both halves now receive forward and reverse skins. This targets a plausible cause of view-dependent triangular openings, but **does not prove the issue is eliminated**.
- Retinted the existing Gothic wall-owned pilasters to warmer neutral stone while preserving the original material palette in non-Gothic procedural themes.
- Added dependency-free `tools/cathedral_visual_audit.py`, which measures green/cyan color prevalence for all ten reproducible captures and optionally compares RGB differences against a previous baseline. The screenshot command runs it automatically.
- Retained prior Gothic ornament, portal geometry, cathedral gallery workflow and clean root.

## Validation limitations

Automated source and image-format tests can run outside Windows. Real SDL3/OpenGL rendering and actual game visuals remain unverified until a Windows capture is available. Green pixels may come from intentional lighting, textures, or effects: color measurements alone cannot establish surface ownership.
