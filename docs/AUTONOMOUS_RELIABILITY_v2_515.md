# v2.515 autonomous reliability

- Captures fast-check baseline before agent work; existing named failures are not treated as new regressions. This is NOT full release approval.
- Stops on new named failures or unreadable failing test output; compilation remains mandatory.
- Saves tracked binary diff and untracked files under reports/autonomous_development/recovery/cycle_NN before rollback.
- Limits each cycle to 30 Git-changed paths (rather than using fast-check architecture inventory).
- Keeps existing Codex execution mode, explicit consent, and no automatic restart.
- Windows build, GUI appearance and FPS remain unverified until run on Windows.
