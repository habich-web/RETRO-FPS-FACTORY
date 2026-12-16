# v1.58.0 — Chamber-roof visibility culling

A complete chamber roof is rendered once at its center anchor. The general 36-unit per-tile culling rule could discard the center while parts of the roof remained within view, causing a sudden missing roof at the visibility boundary. The renderer now retains roof anchor tiles until their distance exceeds 36 plus the roof's circumscribed radius. Other tiles keep normal culling. Roof ownership, collision, world generation and combat are unchanged.

The new focused test validates the source guard and boundary math. Full historical tests, Windows compilation, actual FPS and screenshots are not verified.
