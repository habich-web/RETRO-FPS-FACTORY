# v1.80.0 — Restore last visually confirmed renderer

User reports that v1.79 removed visible cathedral architecture. This release starts from v1.78, the last visually confirmed version, with the renderer preserved byte-for-byte. No new wall geometry or decoration-density change is included.

A fail-closed integrity gate checks the renderer against the v1.78 SHA-256 baseline and rejects the v1.79 unconditional-wall-overlay signature. This deliberately freezes renderer changes until a reviewed change updates the baseline. The gate is a source guard, NOT a visual or Windows runtime test.

The door-correlation hypothesis remains unresolved. Do not claim it is fixed. Next investigate wall tile classification and actual render call paths with deterministic generated worlds and controlled screenshots.
