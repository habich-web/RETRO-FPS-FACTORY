# v2.59.283 — Windows cache-lock resilience

Fixes WinError 5 during the quality gate when writing `.engine_state/test_history.json`. Cache writes use private temporary files, retry transient Windows locks, and degrade to uncached testing if still unavailable. This never marks a failed test as passed. No cathedral geometry changed; v2.59.282 visuals still require A/B evidence.
