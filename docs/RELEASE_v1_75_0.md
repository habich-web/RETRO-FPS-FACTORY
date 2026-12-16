# v1.75.0 — Roof ownership and startup visibility repair

Root cause identified in the renderer: the ordinary textured ceiling was drawn for EVERY interior floor tile, including those owned by 9×9/7×7/5×5 architectural roofs. That ceiling could occlude ornate cathedral roofs through depth testing, explaining why architecture might appear briefly during startup before a flat surface dominates.

The ordinary tile ceiling now renders only for `roofOwner==0`. Chamber roofs still render at their single anchor, and local fixtures/ceilings remain restricted to unowned tiles. No changes to wall collision, gameplay or generator. If the user observes actual vertical flat walls (rather than overhead flat ceilings), a separate wall-ownership issue may remain.

Verified by source-level contract and ZIP CRC. Windows compilation, runtime appearance and complete regression suite not verified.
