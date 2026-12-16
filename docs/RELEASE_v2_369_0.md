# v2.369.0 — Roof-profile coverage for dual-vault cathedral junctions

The portal spandrel renderer used the actual upper roof profile for mixed flat/vault junctions but a constant nominal high ceiling for vault/vault junctions. This could leave a masonry seam below the curved upper roof. All roof seam top samples, clipped endpoints and curvature tests now use `upperAt` for both kinds. Existing protected opening, ownership, lower-bound clipping, and two-sided masonry are retained.

This is a source-level correction. Windows compilation and visual resolution of the dark openings or green surfaces remain unverified.
