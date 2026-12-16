# v2.58.1 — Cathedral roof/doorway geometry exclusivity

- Restrict local vaulted/composed ceiling geometry to tiles without a large-roof owner and without architecture portal solids.
- Prevent legacy overhead cross-beam panels from being emitted inside owned cathedral roofs or actual door portal cells.
- Keep portal lintels and jambs, 9/7/5 large-roof dispatch, and all existing wall decorations.
- Add a source-level regression test for ownership and portal protection.
- Visual release blockers remain active: this change is **not** verified on Windows in-game.
