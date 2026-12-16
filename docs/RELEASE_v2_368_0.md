# v2.368.0 — Curved Gothic roof envelope seam guard

Fixed a structural mismatch in portal spandrel eligibility. The upper seam guard rejected the entire curved-vault section when its protected doorway top reached the nominal higher ceiling, even though the actual vault profile could rise above that ceiling. The guard now samples the actual upper roof envelope at both endpoints and the midpoint, and rejects only when there is no vertical space beneath the real roof. Doorway clearance, reciprocal ownership and roof-following tessellation are retained.

This is a source-level geometry correction. Windows compilation and visual removal of dark gaps or green surfaces are not yet verified.
