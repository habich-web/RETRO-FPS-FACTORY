# Agent 3.4 — Guest installation preview

Existing VM detection now offers an optional VirtualBox unattended Ubuntu installation attempt. It requires explicit approval, a powered-off VM, and a verified cached ISO. A random guest password is displayed once and briefly passed on the local VBoxManage command line; this is a security tradeoff. An attempt marker prevents automatic retries that might overwrite guest data. No host shared folders are added.

**Not yet implemented or verified:** successful Ubuntu unattended installation on Windows 11 Home; guest Codex installation/login; controlled project import/export; four-agent execution inside guest; automatic guest readiness detection. Do not claim autonomous four-agent development is operational.

# Agent 3.3 — Windows 11 Home isolation staging

The launcher can check/install VirtualBox (with approval), validate a user-supplied Ubuntu Server ISO against its publisher SHA-256, and create an isolated VM without host shared folders. It does **not** automatically install Ubuntu, authenticate Codex, transfer project files, run four workers, or import verified changes. Those features are **not yet implemented**. No unrestricted host fallback exists.

VM disks and setup files are stored under `tools/cache/agent33_vm` inside the project. Guest OS processes write to their virtual disk file, not the host filesystem. VirtualBox and Windows may write normal application/system files elsewhere. NAT networking is enabled.

Do not add host shared folders or give agents direct host filesystem access. The source ZIP retains the old coordinator, Git history, and five target images; host-side agents remain blocked.


See GUEST_SETUP_GUIDE.md for Agent 3.5 provisioning scope.
