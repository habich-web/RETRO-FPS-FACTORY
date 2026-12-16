# v2.59.273 — quality gate speed improvement

The Python test quality gate previously walked and content-hashed the complete tests/tools/engine/generator source tree once **per test**. All Python tests used the exact same fingerprint, so this work was redundant.

Now the gate computes that identical conservative fingerprint once, before the test loop, and reuses it for every test. The dependency scope, pass/fail behavior, and cache invalidation policy are unchanged. It reports `python_cache_fingerprint` and `python_test_suite` timing fields in the quality-gate JSON.

This is a focused optimization, not a claim of 50% overall speed improvement. Native C++ test execution and A/B image capture still run; Windows performance has not been measured here. Full visual acceptance remains blocked until supported by actual gameplay evidence.
