# v1.33.0 — Vault illumination continuity

Replaces the cathedral vault's flat per-panel colors with deterministic per-vertex illumination based on the shared roof profile. Crown illumination and directional gradients add depth without changing the geometry, collision, architecture eligibility, or tile ownership. Adjacent panels evaluate identical colors at shared vertices, preventing panel-to-panel lighting discontinuities. This is fixed-function vertex coloring, **not** dynamic lights or shadow casting.

Validation: static regression checks and ZIP integrity. Windows compilation, screenshot quality, and performance remain unverified. The previously disclosed failures in the full historical test suite have not been resolved by this change.
