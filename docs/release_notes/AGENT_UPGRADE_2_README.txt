AGENT UPGRADE 2.0 — 2026-10-29

Added:
- Persistent verified-development memory (reports/autonomous_development/verified_memory.jsonl).
- More focused goal-driven Codex instructions: reusable generator quality, Gothic visual fidelity, FPS, portal integrity.
- Optional reviewed-task priority scheduler (--priority-order), default OFF to preserve existing roadmap order.
- Conservative FPS/submissions/primitives comparison helpers. Missing metrics report NOT_VERIFIED.
- Four automated tests for planning, memory, and metric comparison.

Preserved: existing task-progress files, Git history, build and regression gates, graceful stop,
usage-limit recovery, four-option menu, and automatic health reporting.

Not yet implemented: unattended screenshot comparison or automatic Windows FPS rejection gate.
These require trustworthy repeatable captures and benchmark data; they are NOT claimed here.
No existing progress was reset. Keep the original folder as a backup before switching installations.
Windows compilation and real gameplay were not executed in this environment.
