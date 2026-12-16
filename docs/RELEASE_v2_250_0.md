# v2.250.0 — Gothic boss support corridors

- Validate the actual width of each candidate boss-to-perimeter connection on both sides, rather than only its centreline.
- Count support directions independently: two near-parallel ribs on the same side cannot qualify as a two-direction supported boss.
- Keep the existing minimum of two completed perimeter arches and two reachable support directions.
- Preserve prior vault and doorway geometry.

Visual impact is not verified on Windows; this addresses unsupported ceiling bosses in narrow concave bays.
