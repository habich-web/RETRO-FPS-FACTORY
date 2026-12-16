# v1.59.0 — Distant roof-only visibility

v1.58 kept entire roof-anchor tiles alive outside the ordinary visibility radius. That prevented large roof assemblies from vanishing early, but also drew their floor squares and any tile-bound objects far beyond normal culling. v1.59 preserves the extended visibility of cathedral/arcade/span roofs while rendering **only the roof assembly** for out-of-range anchor tiles. It uses the same local atmospheric/light-pool value as the in-range path. No gameplay, collision, map-generation, or roof geometry changes.

Verification: focused source contract, ZIP integrity. Windows native build, visual effect, FPS, and historical regression suite unverified.
