# v1.29.0 — Cathedral geometry stabilization

## Observed issue
v1.28 screenshot showed oversized grey trusses and dark triangular occlusion around arches. Source inspection found `drawSuspendedGallery` called unconditionally for roofed rooms even when a 9x9 cathedral roof owned the same space. The cathedral also drew four long low trusses across its vaulted ribs.

## Changes
- Exclude suspended 9x9 galleries from any roof-owned space, both at the renderer callsite and inside the gallery function.
- Remove the four low crossing cathedral trusses; preserve segmented Gothic ribs and decorative vault elements.
- Retain roof priority checks and collision/gameplay systems unchanged.
- Add source-level regression test.

## Limits
Source invariants and archive integrity are verifiable here. Windows native compilation, actual geometry screenshots, and audio playback are not verified. The black triangular shapes might have additional causes; check another screenshot before claiming fixed.
