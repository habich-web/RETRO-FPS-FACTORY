# v2.59.205 — Monumental cathedral geometry pass

Major procedural geometry changes (not a collection of version-number-only increments):
- Landmark naves widen from roughly 6–10 world units to 14–17.4 units.
- Landmark room height rises from roughly 8–11 units to 15–18.4 units.
- Landmark floorplan extends to roughly ±6 units transverse to the nave.
- Annex depth and landmark annex height increase to complement the larger naves.
- Curved vault crown relief increases from at most 3.1 to at most 5.4 units.
- Non-landmark corridors become slightly wider and taller.

Existing portal connections are still constructed from shared wall endpoints; doors, collision, weapons and controls are unchanged.

**Risk:** This changes level proportions significantly. Windows compilation, runtime portal geometry, doors, navigation and screenshot appearance remain unverified until the one-click Windows run. Do not claim RIFT ASSAULT fidelity based on source edits alone.
