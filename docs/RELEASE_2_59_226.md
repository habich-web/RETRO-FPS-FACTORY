# v2.59.226 — executable identity and provenance correction

Corrects the embedded Windows executable identity and both window titles, which were mistakenly left at v2.59.224 in the v2.59.225 source. The existing cathedral architecture and gameplay code are retained.

Option 9 now reads expected identity from VERSION rather than hardcoding it, and **stops before screenshot capture** if the freshly built executable reports the wrong identity. Failure diagnostics are packaged automatically. A focused regression test checks source identity and the fail-closed capture guard.

Source tests are not a substitute for Windows runtime and screenshot verification.
