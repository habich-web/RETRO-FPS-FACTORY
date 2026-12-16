# v1.46 — Historical test migration and audit triage

Historical source checks v1.31–v1.36 were tied to removed comment markers and the superseded v1.42 lighting implementation. Their checks now target the actual vault region and cached lighting samples. v1.43 and v1.44 audit tests now validate persistent audit capabilities rather than obsolete version filenames.

The exhaustive v1.40 roof-ownership equivalence test is **not deleted or weakened**. It is excluded from the default *recent* quick audit because its 150-world exhaustive scan exceeds the six-second per-test budget. It remains included in `--scope full` and can be run individually with a longer timeout.

No renderer or gameplay code changed. These are test maintenance changes, not proof of graphical quality or Windows build success.
