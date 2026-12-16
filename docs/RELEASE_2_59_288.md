# v2.59.288 — connected transverse Gothic bays

Adds symmetric, segmented transverse arch ribs between adjacent eligible wall springings, on top of existing wall-to-boss ribs. Validates seven interior sample points to prevent spanning outside a concave room. Rejects too-short or excessively long spans and retains the portal exclusion. Adds separate `cross_rib_segments` and `skipped_spans` runtime counters for automatic diagnostics. All geometry remains inside the existing normal/hidden A/B toggle.

**Limitations:** This does not create a physically continuous multi-room vault or prove runtime visual quality. Source-level tests are not Windows OpenGL validation. Existing visual blockers remain open.
