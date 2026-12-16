# v2.348.0 — Vault-height-aware portal spandrels

Previously portal spandrels used a constant top elevation derived from room ceiling fields. In some vaulted rooms, the sampled roof profile rises above that nominal ceiling, leaving a dark upper strip. Mixed-roof spandrels now follow the sampled vaulted roof height at both ends of each segment; both masonry faces share the same upper envelope. The full-height portal aperture remains protected and degenerate triangles are rejected. Static source tests do not establish Windows compilation or in-game visual quality.
