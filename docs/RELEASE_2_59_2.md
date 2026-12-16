# v2.59.2 — Curved doorway spandrels and watchdog alignment

- Replaced the single oversized full-width vaulted door header with 24 segments that track the actual cathedral vault elevation at both endpoints.
- Uses dark cathedral basalt material for vaulted doorway headers and other curved portal headers rather than a potentially bright generic wall material.
- Keeps the actual door aperture untouched, and retains the F10 door-header diagnostic toggle.
- Updated the architecture watchdog to validate the current roof-backing/no-floating-seam design and the centralized door-ownership function, replacing stale checks for intentionally removed geometry.
- Added mandatory regression checks for curved header tessellation, materials, and clearance guard.
- Source-level Python gate: 16 passed, 0 failed, 6 blocked. The six blockers include Windows-only tests and unresolved visual approval; **no Windows render or graphical breakthrough is claimed**.
