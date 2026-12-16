RETRO FPS FACTORY - Agent 3.0 experimental four-worker coordination

START_FOUR_AGENTS.bat starts 3 coding workers (architecture/performance/gameplay)
and a fourth quality-review worker. Each worker uses its own Git worktree.
Verified code is integrated serially only after review and the FAST_DEV test gate.
Main START_HERE.bat option 2 remains the proven single-agent path.
STOP_AGENT.bat requests graceful stop; progress is stored in
reports/autonomous_development/multi_agent_progress.json.

IMPORTANT LIMITATIONS:
- This is an experimental implementation, NOT Windows runtime-verified.
- The four roles are a concurrency ceiling; three code concurrently, quality
  reviews sequentially before each integration.
- Each worker calls Codex CLI and consumes usage limits independently.
- Git worktrees are NOT OS security sandboxes; unrestricted Codex can write
  anywhere the Windows user can. Keep backups and antivirus enabled.
- Main Git working tree MUST be clean; otherwise coordinator refuses to start.
- The multi-agent roadmap progress is separate from the legacy agent's progress.
  It will NOT infer completed tasks from old Git logs; review roadmap before use.
- A failed integration/test never advances the multi-agent task progress.
- Actual game FPS, visual similarity and Windows operation remain unverified.
- Reference PNGs are aspirational targets, not generated assets or proof of gameplay.
