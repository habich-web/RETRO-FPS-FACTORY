# v1.54.0 — Ceiling composition ownership

**Observed issue:** v1.53 in-game screenshot shows disconnected overhead geometry, dark triangular regions, and crossing structures. A source inspection found that `drawProceduralLuminaire` ran for *every* tile, including tiles already assigned to 9x9/7x7/5x5 chamber roofs.

**Implemented:** Compute `roofOwner` once per rendered tile and suppress independent tile-level luminaires inside chamber-owned footprints. Chamber-level fixtures and vaults remain. This removes a proven redundant composition path but does not prove that every dark gap or beam is fixed.

**Unchanged:** doors, wall materials, collision, combat, procedural maps, existing cathedral geometry.

**Verification:** source-level tests, ZIP integrity. Windows compilation and screenshot comparison required before visual acceptance.
