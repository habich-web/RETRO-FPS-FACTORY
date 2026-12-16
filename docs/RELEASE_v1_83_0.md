# v1.83 — False-door architectural silhouettes

Source investigation identified two specific sources of door-like decorative forms that are NOT functional doors: `drawArchitecture` emitted jambs based only on `zone==3`, and `drawCathedralPowerBays` explicitly drew a "portal silhouette" on each eligible wall bay. Neither checked for an actual doorway. The former has been removed; the latter is now a backed wall relief so its arch reads as wall ornament rather than an open passage. The exposed-face test remains; no new collision, door, or roof geometry is introduced. F8/F9 diagnostics remain.

This addresses demonstrable false-door motifs, not the full visual mismatch or every floor/roof issue. Real Windows compile and in-game results are unverified.
