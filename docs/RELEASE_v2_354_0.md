# v2.354.0 — Vault-to-ordinary portal stone material continuity

The cathedral's portal masonry material override previously used only the room's `kind` to decide whether to apply the Gothic atlas. Some procedurally vaulted rooms are not marked as Gothic masonry kinds, so an adjoining procedural room could render a green industrial wall material at the doorway even though the physical connection belongs to a Gothic vault.

This release extends the **wall-local** Gothic material override to both the local vaulted room and a validated vaulted neighbor, whether the vault is canopy or adaptive. The RAII scope restores the previous material setting after the wall. This targets material continuity, not the root cause of every green pixel. Solid-wall fallback, reciprocal validation and moving-door handling are unchanged. Windows compilation and visual verification remain pending.
