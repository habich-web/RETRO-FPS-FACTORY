# v2.59.294 — roof footprint visibility coherence

Roof-backed tiles outside the ordinary draw radius now use their **roof anchor's** expanded visibility test, rather than an independent tile-centered distance test. This prevents culling the backing at one end of a roof while the roof mesh remains visible. The ordinary in-range ceiling, floor, walls, portals and props are unchanged.

Source-level tests verify anchor-grid consistency for 5/7/9-tile roof footprints and the visibility discrepancy; Windows screenshots are still required to verify whether the dark gaps improve.
