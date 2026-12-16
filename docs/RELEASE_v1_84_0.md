# v1.84.0 — Diagnose the executable that is ACTUALLY launched

Root cause of nonfunctional F8/F9: `LAUNCH_GAME.bat` starts `retro_fps_sector_demo.exe`, whereas v1.82/v1.83 diagnostics were added only to `retro_fps.exe` (a separate renderer). The user's cathedral screenshot comes from the sector renderer, so previous diagnostic edits could not affect it.

This release adds F8/F9 to the actual sector renderer, with an always-visible build identity and mode status overlay. F8 draws architecture without depth occlusion, F9 hides solid-wall backing. Neither changes world generation, geometry placement or collisions. `TEST_CATHEDRAL.bat` runs a fixed seed and prints the cathedral count before launching. If cathedral_rooms=0, this seed is unsuitable; the seed must be adjusted, not assumed to contain a cathedral.

Source checks passed, but Windows compilation and visual correctness require user testing. The actual missing architecture problem is not yet claimed fixed.
