# v2.218.0 — Shared Gothic rib course clearance

Corrected double-application of curvature clearance: the renderer already computes a conservative course-wide lift across every substep, but then applied a separate local correction as well. This could cause excessive offsets and gaps at adjacent stone joints. Now each substep receives only the common course-wide adjustment. The roof and doorway logic is unchanged. Windows rendering is not verified.
