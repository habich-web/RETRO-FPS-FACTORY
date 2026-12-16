# v2.59.277 — Gothic assembly render-space alignment

## Root cause corrected
The v2.59.275 renderer validated support positions along the sector-world longest-wall axis, but applied a **positive** OpenGL Y rotation while rendering sector Y as **negative** GL Z. This reflected the assembly orientation across the world X axis in rooms with oblique wall directions. Consequently, rendered supports could occupy different positions from the wall/door clearance envelopes, producing visually misplaced or hidden geometry.

v2.59.277 negates the assembly angle at the GL transform. It retains world-space placement, the existing clearance envelopes, seed determinism, the A/B hidden-mesh switch, and the fast build/test pipeline. No new ornamental meshes are added.

## Verification
A deterministic transform regression checks cardinal and diagonal axes and ensures both A/B modes retain the same reservations. The Windows build and on-screen improvement are not verified in this environment; run START_HERE option A to obtain matched screenshots.
