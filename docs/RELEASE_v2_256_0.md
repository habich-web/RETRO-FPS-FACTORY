# v2.256.0 — Prevent unsupported ceiling ornaments

Previously, the renderer counted a central ceiling boss as rejected if fewer than two supporting ribs were submitted, but it still drew the carved cross, keystone tiers and eight petals. This left visually floating ceiling details. The boss ornament geometry now draws only after at least two complete rib runs were submitted. Rejected candidates are still counted.

Verification: source regression, archive integrity. Windows build and actual visual behavior remain unverified.
