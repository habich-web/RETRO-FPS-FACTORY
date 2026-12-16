# Local autonomous development (experimental)

From START_HERE choose **D** and select 30, 60, 90 or 120 minutes. The local runner requires **Python 3, Git for Windows, Codex CLI, Visual Studio C++ Build Tools, and Codex authentication/usage access**. These dependencies are **not automatically installed**; first-time Codex login may require interaction. A working internet connection is usually required for Codex model calls.

Before running, keep a separate backup of the last known good ZIP. The runner initializes a local Git repository when necessary, checkpoints successful cycles, and rolls back a cycle if the agent, Windows compilation, or fast tests fail. It does not run an unattended interactive game or FPS benchmark; after the session, run `CAPTURE_AND_SEND.bat` to create the single combined screenshot/diagnostics/FPS ZIP.

The work queue is `config/autonomous_tasks.txt`; edit it to change priorities. Each line is one task. Results and logs appear under `reports/autonomous_development/`. Run `tools/commands/STOP_AUTONOMOUS_DEVELOPMENT.bat` to request a stop at the next cycle boundary. Closing the command window stops the process but may leave uncommitted changes; Git can recover the previous checkpoint.

**Limitations:** This is a bounded autonomous loop, not guaranteed uninterrupted improvement. Codex usage limits, model decisions, missing dependencies, slow builds, compiler errors, and runtime regressions can stop the session. Fast tests cannot prove graphical correctness. Only source changes that pass a Windows build and fast checks are checkpointed. This runner does not automatically create or publish a release ZIP. The existing project source and standard launch/capture workflow remain intact.

**Security:** The agent receives workspace-write sandbox flags where supported, but Windows sandbox enforcement depends on the installed Codex version and OS configuration. Run under a standard user account, review Codex CLI permissions before first use, and do not store secrets in the repository. The runner does not disable antivirus, perform automatic installations, or reboot Windows.

## v2.503 guided installation
Starting a development session now launches a guided prerequisite setup first. One explicit Y/N approval permits installation of missing Python 3, Git, Node.js LTS and Codex CLI from winget/npm. Windows elevation prompts may occur; no antivirus bypass or automatic restart. Setup errors are logged to logs/autonomous_setup.log. Codex sign-in is separate and may require user interaction. Option 6 in the autonomous menu invokes setup alone. A fresh terminal may be needed to refresh PATH after installation.
