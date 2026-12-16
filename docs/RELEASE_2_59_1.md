# v2.59.1 — Closed-portal architectural ornament ownership

## Root-cause candidate
The sector renderer has **four** wall ornament passes. The first two correctly
exclude walls that have a Door object, including closed doors whose `neighbor`
is `-1`. The cathedral pointed-arch and lancet-window passes only checked
`neighbor>=0`, and therefore could still emit tall opaque geometry across
closed animated doors. All four passes now use the same door-ownership test.

This is a targeted geometry fix, not a claim of visual acceptance. The screenshot
slab may have more than one cause. Cathedral roof seams remain blocked pending
Windows scene-specific comparison.

## Verification
Run `python tests/test_v2591_closed_door_architecture.py` and the full quality
gate. The source contract is mandatory and does not replace Windows runtime
visual verification. No existing release has been modified.
