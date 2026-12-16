# v2.57.5 — Shared SDL3 installation repair

The v2.57.4 bootstrap set SDL_INSTALL=OFF by SDL defaults in the FetchContent configuration. Compilation completed, but cmake --install did not install a complete SDK; cache validation correctly blocked the build.

Fix: force SDL_INSTALL=ON in the SDL3 FetchContent bootstrap **and** in the configure arguments. Retain the strict DLL, import library, and CMake config checks. On retry the existing cached SDL3 source and object files are reused where Ninja considers them valid; installation rules are regenerated and the SDK can be installed. Print missing artifacts if validation still fails. No graphics/gameplay source modifications beyond build identity.

Verification here: Python syntax and source contract tests. Actual Windows MSVC compilation and SDK install remain unverified. Do not delete shared SDL3 cache before retrying.
