# v1.27.0 — Cathedral Geometry Stabilization

## Changes
- A chamber-wide ownership check selects the largest eligible 9x9, 7x7 or 5x5 roof composition covering each tile. Smaller ornamental roof systems are suppressed inside that footprint.
- Existing cathedral arches and vault details remain intact, but are no longer mixed with nested roof assemblies at the same location.
- Audio initialization failure now explicitly reports silent fallback and points to the no-audio launcher. No automatic audio reopen loops.

## Limitations
- No native Windows compilation or GPU screenshot was possible in this environment.
- This change removes overlapping *roof systems*; it does not prove all black triangles or depth artifacts are resolved.
- Roof ownership currently scans candidate chamber footprints per visible tile; performance must be measured in the Windows build.
- No intentional collision, door or gameplay changes.
