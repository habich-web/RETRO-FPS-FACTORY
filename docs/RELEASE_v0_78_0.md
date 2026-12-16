# v0.78.0 — Cathedral lighting continuity

- Split large wall surfaces into bounded quads to resolve local lighting variation spatially instead of four-corner gradients.
- Use world-space room light sampling at every vault panel corner for consistent cyan/amber lighting on walls and ceiling.
- Preserve portal, door, collision, combat and movement code.
- Verification: static checks and ZIP integrity only. Windows build and gameplay unverified.
