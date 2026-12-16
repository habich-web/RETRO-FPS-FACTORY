# v2.57.8 — Quality Gate Acceleration

- Native Windows regression suite now uses a separate persistent Ninja test build directory instead of the older serial NMake build.
- Reuses the verified shared SDL3 SDK created by the normal build. No separate SDL3 source bootstrap in native regression tests.
- Builds native regression targets in parallel, and still executes the complete CTest target. All failures remain release-blocking.
- Correctly records quality gate exit code 2 as `BLOCKED` (not `FAIL`) in the timing report.
- Adds timings for native C++ regression, seeded validation and first-frame capture to quality gate JSON.
- The new test build directory may require a one-time initial compilation; later builds can be incremental. Windows timings and runtime behavior require testing on the user's machine.
- No renderer, door or gameplay geometry changes. Known cathedral visual defects remain blocked until visual confirmation.
