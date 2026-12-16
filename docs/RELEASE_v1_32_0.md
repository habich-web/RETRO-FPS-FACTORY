# v1.32.0 — Continuous cathedral vault infill

Replaces the open spaces between the 9×9 cathedral's isolated overhead ribs with a contiguous 36×36 tessellated shallow vaulted soffit. Shared vertex sampling avoids internal cracks; GL culling state is restored. Perimeter, arcade, and rib geometry remains intact. This is a renderer-only architectural treatment; no navigation, doors, audio, or gameplay modifications.

**Verification:** static regression tests and ZIP integrity only. Native Windows compilation, visible black-gap resolution and frame-time impact require in-game validation. The 1,296 quads per eligible chamber may add GPU/CPU cost; optimize or batch if benchmarks warrant it.
