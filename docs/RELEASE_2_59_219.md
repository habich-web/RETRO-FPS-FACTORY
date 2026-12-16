# v2.59.219 — Cathedral overlap-prevention pass

- Single owner for the tall nave wall facade: the older full arcade is no longer drawn on top of the monumental clerestory on tall (>=8-unit) cathedral walls. Shorter cathedral rooms retain their previous arcade.
- Reserve lateral clearance within each bay for buttresses, cornices, plinths and gallery rails; narrow pier positions to avoid neighboring bays intersecting.
- Shared vaulted-roof transverse rails are emitted once at each bay boundary rather than twice in the same depth plane.
- Reduce roof-boss footprint so bosses remain inside their own roof bays.
- Preserve door and portal exclusions, collision and player controls. This is an overlap-prevention step, not a complete 3D intersection solver; intentional structural joints remain allowed.
- Windows visual results are unverified until option-9 diagnostics are inspected.
