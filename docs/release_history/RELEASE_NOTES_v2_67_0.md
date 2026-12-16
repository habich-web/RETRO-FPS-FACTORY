# v2.67.0 — Gothic Material Reconstruction & Automated Spatial Review

This release changes actual cathedral materials and expands the automated screenshot system. It does **not** claim to fix the unresolved triangular vault openings.

- Cathedral planar ceilings (where applicable) now use deterministic dressed basalt rather than the randomized factory ceiling palette, avoiding a potential seed-dependent green material source. Vaulted rooms continue to omit redundant planar ceilings.
- Gothic wall plinths use neutral masonry instead of cyan-biased tinting. Other procedural themes remain unchanged.
- Added `cathedral_spatial_diagnostics.py`: an 8x6 grid of green pixel coverage, a red-overlay heatmap, and pass-omission pixel transition counts that distinguish pixels disappearing from pixels revealed. No third-party dependencies.
- Added `cathedral_release_gate.py`: checks capture completeness, worst green view, average coverage, and optional baseline comparisons. Never declares a visual fix solely from pixel metrics.
- The existing ten-view gallery, six render-pass isolations, visual audit and historical source regressions remain in place.
- Added automated tests for the new diagnostics and material selection.

## Limitations

No native Windows SDL3/OpenGL build or runtime visual check was performed in this environment. Pass isolation is subject to occlusion; the visual gate explicitly reports `visual_quality_verified=false`. The original triangular roof gaps remain an open defect. The user should run option B once only after this substantial release, rather than repeated intermediate tests.
