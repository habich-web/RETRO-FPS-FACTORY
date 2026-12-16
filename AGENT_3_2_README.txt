RETRO FPS FACTORY - Agent 3.2 secure workspace

START_FOUR_AGENTS.bat launches a real Windows Sandbox instance with ONLY the
RETRO_FPS_FACTORY folder mapped from the host. Project files can be written inside
that mapping. Other host files are not directly mapped. Sandbox system files and
software installs remain in the disposable sandbox and disappear on shutdown.

Requirements: supported Windows edition with Windows Sandbox feature enabled,
virtualization, and sufficient memory. The script does NOT disable antivirus,
turn off Windows security, or silently enable optional Windows features/reboot.
First run may need winget, Python 3.13, Git, Node.js, Codex installation and
Codex login INSIDE the sandbox. Winget absence blocks auto-bootstrap safely.

The mapped folder is writable, so agents can modify the project. Sandbox networking
is enabled for dependency downloads and Codex authentication; this is not a network
security boundary. Existing host processes (including Windows/AVG) may still write
outside the folder. Sandbox system/tool files are created inside the disposable VM,
not all within the mapped project; this is deliberate OS isolation.

Launch START_FOUR_AGENTS.bat on the host to open Windows Sandbox.
Do not invoke the Python coordinator directly on the host; it is blocked. To stop, run STOP_AGENT.bat inside
sandbox (or the host mapped project folder) and wait for the coordinator to exit.
Closing Windows Sandbox immediately may interrupt work; verified commits and progress
saved to the mapped project persist. Keep your original engine backup.

This release has NOT been executed on Windows Sandbox in this environment.
