AUTONOMOUS DEVELOPER - HEALTH AND EFFICIENCY

The simple startup menu is unchanged.
After START / RESUME AI DEVELOPER stops gracefully, the latest report is:
  reports\autonomous_development\HEALTH_REPORT.txt
It is printed automatically in the agent window as well.

This report distinguishes verified source/build/test checkpoints from
UNVERIFIED Windows gameplay, screenshots and FPS. It does not delete reports.

Practical efficiency priorities for future development:
1. Fix the seven known historical regression tests instead of treating them as permanently acceptable.
2. Profile FPS using identical seeds, resolution and graphics settings before/after each optimization.
3. Reuse existing build outputs and caches locally, but always compile changed C++ source.
4. Run focused tests while developing, then the full regression gate before committing.
5. Bundle related architecture changes into coherent verified checkpoints; avoid large unreviewed rewrites.
6. Stop retrying tasks that cannot produce meaningful changes; preserve diagnostics and ask for review.
7. Capture cathedral screenshots at meaningful milestones, not after every tiny change.
8. Maintain Git checkpoints and restore on new regressions; never disable antivirus.

IMPORTANT: The Windows Codex compatibility mode has unrestricted Windows-user
permissions. This release does not change or improve its security isolation.
