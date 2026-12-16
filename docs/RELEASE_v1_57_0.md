# v1.57.0 — Roof composition performance and dead-code removal

The renderer now resolves all eligible 9x9, 7x7 and 5x5 roof assemblies once per render pass and stores the result in a tile-sized lookup. This replaces repeated per-tile `drawnRoofFootprintForTile` scans, while preserving the same `canDrawRoofAt` acceptance criterion and roof priority. The lookup is rebuilt for every draw and never survives a map change.

The suspended-gallery rendering branch was unreachable: a 9x9 eligible gallery footprint is also, by definition, a dominant 9x9 cathedral footprint. The v1.56 exclusion guard always rejected it. Removed the dead per-tile eligibility and footprint scan, retaining the gallery helper for a future independent gallery-zone implementation.

Source-level verification does not establish a native Windows build, visual quality or measured FPS. This release intentionally makes no new architecture additions.
