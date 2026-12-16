Agent 3.1 — Fail-closed workspace protection

IMPORTANT: The previous agent used --dangerously-bypass-approvals-and-sandbox and could write outside the project. This release removes that option and sets TEMP/TMP to tools/cache/agent31_tmp.

Windows filesystem confinement CANNOT be guaranteed merely by setting TEMP, Codex workspace-write, or Git worktrees. Therefore this coordinator now BLOCKS startup unless RETRO_FPS_OS_SANDBOX_CONFIRMED=1 is set by an administrator who has actually configured and verified OS-level confinement. This flag is an attestation, NOT a sandbox or a bypass of Windows permissions. Do not set it merely to silence the error.

A Windows Sandbox or appropriately restricted VM/container must be configured separately with only an approved workspace writable, and with Codex/compiler dependencies installed inside. Do not disable antivirus. Windows and system tools may still generate system files outside the project.

This release deliberately prioritizes your no-outside-project-writes requirement over automatic unattended startup. Without verified confinement, the four-agent launcher will stop safely. No claims of verified Windows sandbox behavior are made.
