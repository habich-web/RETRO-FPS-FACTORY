# Agent 3.3 — Automatic Ubuntu ISO acquisition

The first-run Windows VM launcher now fetches the Ubuntu 26.04.1 LTS Server amd64 ISO and SHA256SUMS from `https://releases.ubuntu.com/26.04.1/`, checks SHA256, and caches the ISO under `tools/cache/agent33_vm/ubuntu_iso`. A matching cached ISO is reused. An invalid or partial download is not used for VM creation.

**Security limitations:** HTTPS and a matching SHA256SUMS do not independently authenticate the publisher's signed checksum file. GPG verification is not implemented. The VM is still an installation-stage preview: guest OS installation, Codex login, secure project import/export, and autonomous guest workers are **not** implemented. The host coordinator is not started. The user must approve VM creation and complete the Ubuntu installation interactively.

No executable is run from the ISO on the Windows host. The VM has no host shared folders, clipboard, or drag-and-drop.
