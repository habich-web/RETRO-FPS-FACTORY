# v2.59.178 — Architectural visibility and build efficiency

- Reorder the sector demo's existing architectural detail after opaque wall/portal backing, preserving depth testing and door collision. Apply a small, scoped polygon offset to resolve coplanar stone trim. The F8 reveal mode still disables depth testing only for the architecture pass.
- Consolidate three redundant CMake build subprocess invocations into the main Ninja build target set, retaining their incremental regression executables and checks.
- Move v2.59.177 release notes from the project root into docs/ to satisfy root hygiene.
- Source checks only here; visual improvement and Windows timing must be measured from the one-click Windows diagnostic capture.
