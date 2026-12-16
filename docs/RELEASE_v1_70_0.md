# v1.70.0 — Vault-attached structural ribs

The previous cathedral ribs used a fixed Y range (.733–.799) even though the continuous vaulted ceiling occupies approximately .807–.849. This left ribs visibly detached from the soffit. The rib segments now sample the same vaultHeight(u,v) function used by the ceiling, overlap its surface by .004 units and project .046 units into the room. Existing single-axis rib layout remains. No gameplay/collision changes intended.

Verification: targeted source tests and ZIP CRC; Windows compilation and visual result unverified.
