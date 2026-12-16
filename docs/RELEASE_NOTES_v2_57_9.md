# v2.57.9 — Portal-aware cathedral wall relief

- Suppress wall-mounted architectural relief on solid wall faces that border a **real** portal tile, using the existing shared architectureSolids portal lintel signature.
- Keep decoration on all other exposed wall faces, including cathedral bays, and retain the actual door portal meshes and collision geometry.
- No changes to world generation, collision, or roof ownership.
- Added structural regression test for the portal-aware guards.

## Verification limits
Python source tests and ZIP validation are not Windows runtime visual verification. The white slab defect is **not yet confirmed fixed**. Capture the same decorated cathedral doorway from Windows gameplay, including F8/F9 diagnostic views, and compare before visual release approval. This release tests a targeted hypothesis; additional contributors may remain.
