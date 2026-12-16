RETRO FPS FACTORY - Continuous AI Developer

START_HERE.bat: 1 Play Game; 2 Start/Resume AI Developer; 3 Request Stop; 4 Exit.

IMPORTANT: The developer runs in the current console window. To stop it while it
is busy, open STOP_AGENT.bat in a second window. STOP is cooperative: the current
Codex/build/test cycle may take up to 15 minutes or longer before it stops.
Do not force-close the window unless necessary; interrupted work may not be verified.

On restart, Git checkpoints and the task roadmap are read again, so verified
work is preserved and pending tasks continue. When the roadmap finishes, the
supervisor appends a reviewed batch of scoped tasks and continues. A repeated
error stops the agent rather than spinning indefinitely. It does NOT promise
that all work is safe, correct, or productive. No unattended Windows runtime
verification was possible in the packaging environment.

SECURITY: Codex runs with unrestricted Windows-user permissions; no project-only
sandbox is enforced. Keep backups and antivirus enabled. The program does not
install a system-wide stop button; STOP_AGENT.bat is a separate one-click stop.
