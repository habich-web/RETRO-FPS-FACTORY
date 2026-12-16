# v2.314.0 — Windows build entrypoint and root cleanup

- Restored missing `tools/build_msvc_cmd.bat` from v2.304.0 (unchanged).
- Archived accumulated root release notes in `docs/release_history/`.
- Updated root-folder contract to preserve the actual Windows entrypoints and VERSION.
- Added release checks for capture entrypoints, called build scripts, and build script dependencies.
- Added `tools/commands/RELEASE_PREFLIGHT.bat` for one-click packaging verification.
- No gameplay renderer modifications. Windows compilation remains unverified.
