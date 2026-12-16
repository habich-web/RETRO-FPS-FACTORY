# v1.45 — Bounded test audit

The default `python tools/run_source_audit.py` now runs recent (v1.30+) checks only. Use `python tools/run_source_audit.py --scope full --timeout 30 --jobs 4` to run all historical tests, including expensive native builds. Both modes retain timeouts, parallel execution and failure reporting. Passing the recent suite does not clear historical failures or verify Windows rendering. No gameplay/renderer changes.
