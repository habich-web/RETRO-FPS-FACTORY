# v2.57.4 — Smart Build Performance

- Adds `tools/incremental_test.py`, a conservative SHA-256 cache for eight native regression executables invoked during BUILD_ONLY.
- Cache requires identical test executable bytes and CMakeCache.txt. Failed tests are never cached; missing config disables reuse.
- Force a fresh native test run with `set RFF_FORCE_TESTS=1` before launching.
- Existing CMake incremental compilation and SDL3 object reuse remain enabled; no graphics or generator quality features were removed.
- Release quality gate and architectural visual watchdog still run separately. Full tests remain available in menu option 5.
- Caches are per extracted working directory. Cross-version SDL3 reuse is NOT yet implemented; moving CMake caches between source directories is unsafe.
- Windows compilation and performance improvements are NOT verified here.
