# Windows Codex execution diagnosis — v2.514.0

The v2.512.0 agent log reports `sandbox: read-only`, `approval: never`, and a PowerShell command blocked by policy despite the launcher passing `--sandbox workspace-write`. This is an **effective permissions problem**, not an engine-source problem.

## Safe default

Options 1–4 **do not** bypass security restrictions. They now fail fast with `blocked_windows_sandbox` instead of burning tokens on tasks that cannot modify files. This conservative guard is specific to the observed Windows/Codex configuration.

## Explicit opt-in compatibility mode

Option **D → 8** asks for explicit consent to launch a **30-minute** session using Codex `--sandbox danger-full-access`. This may permit the commands blocked by Codex's Windows sandbox, but is NOT guaranteed: enterprise policy, Windows controls, or antivirus may still block commands. Codex then runs with the current Windows user's privileges, including potential access beyond the project directory and network. Prompt instructions are not a security boundary. **Do not choose option 8 unless you accept that risk and have a backup.** Do not disable antivirus or administrator controls. Option 8 is not an automatic fallback.

## Development safety

The runner retains the project-local Git snapshot, one-cycle-at-a-time tests, rollback of project source on failure, and stop-request support. Git rollback does **not** reverse changes outside the project. The existing no-change diagnostic stops after the first ineffective attempt. The runner cannot guarantee prevention of destructive agent commands when unrestricted mode is enabled.

## Verification

Python syntax and archive integrity were checked in the authoring environment. Codex execution and Windows build/tests have not been verified on the user's machine. Look for `cycle_verified`, not `cycle_started`, to confirm a tested change.
