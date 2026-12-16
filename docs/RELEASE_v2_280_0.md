# v2.280.0 — Windows MSVC compilation hotfix

Fix C2065 undeclared `vaultRoom` at `engine/src/sector_demo.cpp:5067`. The `completeCurvedRib` validation lambda is declared before the per-room `vaultRoom` binding. Its course-height bound now uses the supplied arch apex, which the per-room caller already places below the ceiling. This is a compile repair, not a new graphical feature.

Windows MSVC build and actual capture require user verification.
