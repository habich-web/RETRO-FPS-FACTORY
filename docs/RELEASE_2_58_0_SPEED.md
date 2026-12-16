# v2.58.0 — Unified native build acceleration

The main MSVC build now configures CMake with `BUILD_TESTING=ON`. The release quality gate reuses the same build directory and compiled core libraries instead of creating a second Ninja test build. It builds any remaining tests with parallel compilation and runs the entire registered CTest suite. Existing build folders are reconfigured automatically.

All visual blockers remain active. No architecture or gameplay changes were made.

Local checks verify source contracts and packaging. Windows compilation, native test execution, game launch and performance improvement require a fresh Windows run; no speedup is claimed in advance.
