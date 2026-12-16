# v2.59.313 — Per-room ceiling-ray intersection

Replaces camera-room reference-plane projection with nearest candidate indoor room ceiling-plane intersections. The roof-ray audit now reports ROOF_RAY_ACTUAL_CEILING with room and ray distance. This remains a diagnostic, not proof of curved-vault mesh intersection or a visual fix.

## v2.59.310 Windows MSVC compilation repair
Renamed the local `near` boolean in the world-renderer roof tile audit to `withinNearRadius`. Windows headers can define `near` as a calling-convention keyword/macro; the previous name caused C2513 and cascading syntax errors in MSVC. Diagnostic conditions and gameplay are otherwise unchanged. Windows build not verified locally.

# v2.59.309 comparison plan

Run START_HERE.bat -> A and compare the same four upward camera captures, surface-owner captures, and depth occupancy probes. Look for decreased clear-depth pixels at the specific dark rectangles; ensure intentional outdoor openings remain visible. Do not claim visual approval without Windows evidence.

## v2.59.309 roof-ray investigation
Capture-only 12x6 camera ray samples correlate depth-clear pixels with approximate world-space ceiling intersections and containing sector IDs. Logs are included in the A/B ZIP. These projections are diagnostic hypotheses, not proof of roof coverage; no gameplay geometry changed. Windows build and captures remain unverified.


v2.59.309: Added opt-in actual-renderer roof tile ownership/coverage audit, camera-centered 17x17 tile sample and whole-world branch totals. Included in existing ray probe logs. Diagnostic only; Windows compilation and visual correction not yet verified. Sector room IDs and renderer grid tiles are separate coordinate systems and are not assumed equivalent.


## v2.59.311
Added ROOF_RAY_GEOMETRY capture-only output for depth-clear rays: sector roof owner, expected renderer submission, distance cull and candidate-versus-camera ceiling height. This is a classification diagnostic, not proof of triangle intersection or a visual fix.

## v2.59.313
Inspect ROOF_RAY_WALL_PATH entries in capture logs to distinguish solid-wall, portal-height, and no-wall-hit outcomes. Windows runtime unverified.

## v2.59.315
No new Windows A/B captures yet. Use option A and inspect ROOF_RAY_SUBMITTED_COVERAGE lines.

## v2.59.318
Capture-only exact ray-to-submitted-wall-triangle intersection and facing audit; no gameplay geometry changes.
