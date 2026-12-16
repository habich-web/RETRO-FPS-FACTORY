# v2.57.2 — Architectural Geometry Diagnostics

- Updated actual sector executable HUD, window title and new-game title to 2.57.2. This removes stale 2.56.7 labeling from newly compiled binaries.
- Added `--geometry-report <path>` alongside `--validate` for the sector executable. Writes one CSV record per actual generated room wall, including room, vault eligibility, neighboring room, opening clearance and portal header height.
- Flags potentially closed portals and large upper portal masonry for targeted diagnosis; these are **candidates**, not proof of graphical defects.
- Cathedral test launcher now writes `reports/cathedral_geometry_seed18484.csv` for a fixed seed.
- Preserved renderer geometry and roof composition to avoid sacrificing the visually improved ceiling. White slabs and missing doors are NOT claimed fixed.
- Native Windows compile, launch and image comparison remain to be verified on the user's machine.
