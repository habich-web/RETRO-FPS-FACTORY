# v2.67.1 — Automatic capture repair

- Replaced fragile `CALL :CAPTURE` subroutine with an external capture helper batch file.
- Clear prior captures to prevent stale images from being mistaken for current results.
- Validate all ten expected camera views before running image analysis.
- Fail visibly if spatial diagnostics are missing; preserve capture logs.
- No renderer or gameplay changes.
- Windows runtime test pending.
