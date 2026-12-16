# Test speed v2.59.273

The Python release-gate source-contract tests now run with up to four bounded worker subprocesses, while the existing all-source cache fingerprint, per-test pass/fail results, log files, and cache persistence remain unchanged. A failure still blocks the gate. The main thread alone reads/writes cache state and prints ordered results.

For troubleshooting, `RFF_PY_TEST_WORKERS=1` selects serial execution; this is not required for normal users. The native C++ regression suite, deterministic captures, architectural watchdog and visual blockers are unchanged.

This is an incremental optimization, not the requested cross-release build-cache overhaul. No Windows performance claim is made until timings are measured.
