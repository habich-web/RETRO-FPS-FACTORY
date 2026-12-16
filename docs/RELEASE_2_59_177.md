# v2.59.177 — Architecture occlusion audit and incremental build improvement

- New real-executable capture-only F8/F9 environment modes. Same room/camera yaw=0: normal, reveal architecture through walls, hide solid backing. No normal-gameplay change intended.
- Python standard-library RGB BMP comparison reports changed-pixel fractions; does not claim hidden details automatically become visible.
- One-click package includes architecture_occlusion_audit.json. If present, room images are included in diagnostics by the package's image globbing logic (see packaging verification).
- Corrects stale one-click identity expectation 2.59.169 -> 2.59.177.
- Removes redundant second CMake configure per incremental build. Ninja/CMake automatically detect changed build definitions. First build still configures.
- Windows build/captures not verified in this environment.
