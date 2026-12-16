# Root layout policy

The root is reserved for START_HERE.bat, LAUNCH_GAME.bat, CMakeLists.txt and VERSION.
Historical release notes live in docs/release_history/.
Runtime reports live in reports/, logs in logs/, generated games and binaries in dist/, and build caches in tools/cache/.

Run `py -3 tools/check_root_layout.py` to flag unexpected root files. This is non-destructive and will never move or delete user files.
