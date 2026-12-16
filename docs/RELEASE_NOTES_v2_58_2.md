# v2.58.2 — Doorway-safe ceiling seam guards and truthful runtime version

Screenshot received on 2026-10-25 shows HUD 2.57.5 despite later release labels. The runtime HUD/title were hard-coded and have now been updated to 2.58.2. The screenshot therefore does not prove which source release was running.

Roof seam caps now require ordinary open-floor cells on both sides and absence of architectural solids, preventing the seam system itself from crossing portal/decorative architecture. This is a conservative geometry safety fix, **not** proof that the recurring white slab or ceiling gap is eliminated. Existing roof systems and all native tests are preserved.

New automated source tests verify the runtime identity and seam guards. Windows visual approval remains BLOCKED until matched gameplay screenshots confirm doorway clearance and ceiling continuity.
