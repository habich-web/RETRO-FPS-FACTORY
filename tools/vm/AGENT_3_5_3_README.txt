AGENT 3.5.3 - INTERACTIVE CODEX SIGN-IN VIA SSH

Run START_FOUR_AGENTS.bat, choose 4, then type LOGIN when asked.
The launcher checks the existing VM and trusted SSH host fingerprint, tests
SSH key authentication, and checks `codex login status` in Ubuntu.
If already authenticated, it does not launch a new sign-in.
Otherwise it runs `codex login --device-auth` over an interactive SSH session.
Complete the browser authorization yourself. Do not share device codes or tokens.
A passphrase-protected SSH key may ask for its passphrase multiple times.

This does not install or run Codex on Windows, change VM networking, expose
host folders, store passwords, start coding agents, or disable SSH passwords.
Codex may require a newer Node.js runtime than the Ubuntu package version;
if the CLI cannot start, do not assume sign-in succeeded. Report the error.

Status: Windows launcher and PowerShell syntax not executed on Windows here.
Codex authentication and the four-agent system are not verified by packaging.
