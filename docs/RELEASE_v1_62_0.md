# v1.62.0 — Directional cathedral masonry shading

The cathedral previously colored each cuboid uniformly, so top, side and underside faces looked equally illuminated. This release gives the cathedral's stone geometry directional per-face shading: top 1.08×, underside 0.49×, sides 0.76–0.95×. The effect reuses each stone's seeded material color and restores it after drawing. No dynamic lights or shadows are claimed; no geometry, collision or gameplay changes intended.

Verification: source-contract test and ZIP integrity. Windows compilation and appearance remain unverified. Legacy tests may assert old renderer patterns.
