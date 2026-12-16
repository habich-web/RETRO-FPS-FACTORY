# RETRO FPS FACTORY v2.59.325

## Cathedral geometry
The adaptive vault renderer now uses the neighboring room's actual curved roof profile when joining reciprocal indoor vaulted rooms. The new masonry only spans the vertical interval between the two profiles above the portal lintel, and is submitted once per room pair. This targets the triangular openings observed in user screenshots; it is not yet a verified visual fix.

## Fast captures
Option B preserves the existing four-view contact sheet and additionally captures two angled junction views (`cathedral_room27_junction.bmp`, `cathedral_room39_junction.bmp`). No full A/B suite is required for this visual iteration.

## Verification
11 targeted source regressions and 3 root-layout tests passed in Linux. Windows MSVC compilation and in-game visual outcome are not verified here. No claim of eliminated gaps is made.
