# v1.26.0 — Architectural Renaissance visual acceptance checkpoint

This release consolidates v1.25 architectural work and adds a reproducible source preflight and a Windows visual-acceptance checklist. It deliberately avoids unverified renderer changes immediately before the milestone.

## Windows procedure
1. Extract the ZIP to a new directory. Run `START_HERE.bat` and select **5** to run native tests, then **1** to build and launch.
2. Stand in a monumental cathedral room, aim at a vault/arch/pilaster junction and capture one screenshot including nearby walls and a door if possible.
3. Check for: missing ceiling faces; holes or light leaks at vault springlines; detached rib ends; arches clipping walls; floating capitals; door distortion; obvious z-fighting; frame stutter; broken movement or mouse aim.
4. Send screenshot plus any build errors. Video only if the defect happens during movement.

## Acceptance gates
- ZIP integrity and source preflight: machine-checkable here.
- Windows C++ compilation and runtime tests: must be run on target machine.
- Geometry visibility, aesthetics, performance, door behavior: require actual Windows playtest.
- No claim of visual acceptance before screenshot review.

## Scope
Preserves the v1.25 renderer, gameplay and collision logic. Adds milestone documentation and automated preflight. Future architectural expansion depends on observed defects, not speculative decoration.
