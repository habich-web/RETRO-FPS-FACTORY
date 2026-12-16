# v2.59.313 — Per-room ceiling-ray intersection

Replaces camera-room reference-plane projection with nearest candidate indoor room ceiling-plane intersections. The roof-ray audit now reports ROOF_RAY_ACTUAL_CEILING with room and ray distance. This remains a diagnostic, not proof of curved-vault mesh intersection or a visual fix.

## v2.59.310 Windows MSVC compilation repair
Renamed the local `near` boolean in the world-renderer roof tile audit to `withinNearRadius`. Windows headers can define `near` as a calling-convention keyword/macro; the previous name caused C2513 and cascading syntax errors in MSVC. Diagnostic conditions and gameplay are otherwise unchanged. Windows build not verified locally.

# v2.59.309 — Distant ordinary-ceiling coverage

The v2.59.306 depth probe found uncovered pixels in the cathedral upward views. Source inspection revealed an asymmetric distance branch: owned Gothic roof tiles continued rendering beyond the ordinary 36-tile visibility radius, but adjacent non-owned interior ceiling tiles were skipped. This release draws ordinary interior ceiling triangles for an additional 9-tile band, using the same shared-grid heights and depth-writing OpenGL path. It excludes outdoor and solid tiles and does not generate doorway slabs. This is a targeted hypothesis, not proof that every dark region is fixed. Windows build and screenshots are required.

## v2.59.309 roof-ray investigation
Capture-only 12x6 camera ray samples correlate depth-clear pixels with approximate world-space ceiling intersections and containing sector IDs. Logs are included in the A/B ZIP. These projections are diagnostic hypotheses, not proof of roof coverage; no gameplay geometry changed. Windows build and captures remain unverified.


v2.59.309: Added opt-in actual-renderer roof tile ownership/coverage audit, camera-centered 17x17 tile sample and whole-world branch totals. Included in existing ray probe logs. Diagnostic only; Windows compilation and visual correction not yet verified. Sector room IDs and renderer grid tiles are separate coordinate systems and are not assumed equivalent.


## v2.59.311
Added ROOF_RAY_GEOMETRY capture-only output for depth-clear rays: sector roof owner, expected renderer submission, distance cull and candidate-versus-camera ceiling height. This is a classification diagnostic, not proof of triangle intersection or a visual fix.

## v2.59.313
Capture-only 3D wall/portal ray traversal for uncovered samples. Records first blocking wall and actual ray height. Does not change gameplay geometry.

## v2.59.315
Actual wallQuad-submission band coverage correlated against blocked depth-clear camera rays; diagnostic only.

## v2.59.318
Capture-only exact ray-to-submitted-wall-triangle intersection and facing audit; no gameplay geometry changes.
