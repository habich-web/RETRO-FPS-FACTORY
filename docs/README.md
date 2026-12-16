RETRO FPS FACTORY v2.56.0 — Native test diagnostics hotfix

This cumulative source release preserves the v2.55.2 engine and adds stage-by-stage diagnostics to `sector_factory_tests`. It reports filesystem errors explicitly, uses a unique temporary export directory to avoid collisions between concurrent test runs, and catches standard C++ exceptions so filesystem failures are reported rather than appearing as an opaque runtime abort.

This is a diagnostic hardening release, not a claim that the original Windows-only failure has already been reproduced or conclusively fixed. Run option 5 (Run automated tests) and share `tools/cache/build_msvc_tests/Testing/Temporary/LastTest.log` if `sector_factory_tests` still fails.

## v2.56.1 quality-gate repair
The source ZIP is optional after extraction; a missing adjacent archive is NOT_VERIFIED, not a launch failure. Native regression testing now prints an explicit running notice. On Windows, the full native suite and render checks still run and actual failures still block launch. The cathedral fix from v2.56.0 is retained. Windows runtime remains unverified here.


v2.56.2: Reject overlapping smaller roof ownership; preserve larger cathedral roofs. Source checks only; Windows runtime not verified.


v2.56.3: Add narrow overhead trim at boundaries between differing roof ownership regions. Needs screenshot-based Windows validation.

2.56.4: Ceiling seam trim now skips outdoor and solid neighboring tiles; avoids trim across exposed openings and solid masonry. Windows visual test pending.

2.56.5: Also restricts ceiling trim emission to traversable indoor tiles; adds regression guards for both axes. Windows compilation and gameplay not verified.

## v2.56.7 experimental portal-vault fix
Non-door portal headers now follow the curved vault boundary rather than forming full-height planar caps. This is a candidate fix for the observed white slab; the exact root cause and Windows visual result remain unverified. The game window and launcher identity have been updated to v2.56.7. Preserve prior releases and compare in-game screenshots.

## v2.56.9 self-maintenance (experimental)

`tools/self_maintenance.py` stores SHA-256 test-input fingerprints in
`.engine_state/test_history.json` and an audit trail in
`.engine_state/cleanup_history.json`. The quality gate reports `CACHED_PASS`
separately from freshly executed `PASS` checks. Only Python contract tests and
the Windows native C++ regression suite currently use this cache; generated-world
validation and first-frame capture still run on each gate invocation.

For safety, the dependency scope is deliberately broad: source changes in tracked
engine/tools/tests invalidate relevant cached tests. It is not yet a complete
transitive dependency graph and does not promise the absolute minimum tests.
The native cache also depends on the available VS command environment; do not
use it as a substitute for periodic clean full regressions. The cleanup allowlist
currently contains only a disposable maintenance temporary file. No user data,
source, builds, diagnostics, backups or assets are automatically removed.

Run `python tools/self_maintenance.py` to audit the cleanup action. Windows
runtime and MSVC verification are still required. Visual baseline verification
remains BLOCKED until a trustworthy matching capture is supplied.

Renderer benchmark collection and seed-matched regression gates: [PERFORMANCE_REGRESSION.md](PERFORMANCE_REGRESSION.md).
