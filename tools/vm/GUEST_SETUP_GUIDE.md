# Agent 3.5.2 — secure SSH provisioning

Prerequisites already completed by the user: existing Ubuntu 24.04.5 VM `RetroFPS-Agent33-Isolated`, SSH service active, loopback-only VirtualBox NAT forwarding `127.0.0.1:2222 -> guest:22`, verified Windows SSH public-key authentication, and a previously trusted SSH host key.

Run `START_FOUR_AGENTS.bat`, option **3**. The launcher checks the running VM and forwarding rule, checks strict SSH host-key verification and key-only login, and asks you to type `PROVISION` before transferring `tools/vm/GUEST_BOOTSTRAP.sh` using SCP and executing it. The Ubuntu `sudo` command may prompt for the guest password. Ubuntu package installation requires internet access; Codex CLI is installed via npm, and Codex authentication is still interactive (`codex login` over SSH).

No ISO download, VM recreation, host-side coding agents, shared folders, clipboard, or automatic source import. This package does NOT start four agents. The existing `multi_agent_coordinator.py` still targets Windows Sandbox and must not be invoked in the Linux guest as-is. A separate Linux-only coordinator, scoped source staging, review and export pipeline must be built and tested before agent execution can be enabled.

Security: Do not share your SSH private key. The bootstrap currently installs npm's latest `@openai/codex` without a pinned version, so review its upstream package and supply-chain risk before approval. Ubuntu account password authentication remains enabled until key-only provisioning and recovery have been tested. A host-loopback NAT rule limits inbound reachability but is not a complete guest sandbox: guest NAT outbound internet remains available.

If a connection check fails, stop and inspect the VM/SSH settings; the script will not modify VirtualBox networking. To cancel provisioning, enter anything other than `PROVISION`.
