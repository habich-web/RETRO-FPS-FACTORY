# v2.59.269 — Gothic assembly visibility candidate coverage

The v2.59.268 matched A/B captures showed a very small screen-space contribution from polygonal Gothic assemblies. The existing placement loop considered only one in four rooms, and only one of five material families could become an assembly.

This release retains the original selections and additionally considers every room with index `ri % 4 == 2` for an assembly. The existing room-wall, doorway, neighbor-envelope, and separate-support tests are still required before placement. No collision geometry is changed. The normal/hidden A/B toggle and deterministic seed remain intact.

This is a **candidate coverage improvement**, not verified graphical success. Use START_HERE option A to generate a new matched capture ZIP; compare against the v2.59.268 baseline to measure pixel coverage and inspect visual defects.
