# v1.56.0 — Suspended gallery overlap exclusion

An uncovered cathedral roof footprint can receive fallback local ceiling geometry after the v1.55 correction. The former gallery condition could still draw a 9x9 suspended gallery on that same footprint, reintroducing crossing beams. This release adds a footprint exclusion guard: a gallery must have no dominant roof footprint anywhere within its 9x9 extent. This is a conservative visual correction; in some maps it may suppress galleries entirely. Combat, doors and map generation are unchanged.

Verification: new source contract, ZIP integrity. Native Windows compilation, actual appearance, and the full regression suite are not verified.
