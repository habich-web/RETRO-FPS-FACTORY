# v2.66.0 — Vault roof attribution and stone palette

- **Corrected a diagnostic interpretation:** the old `ceiling` isolation hides planar `surface()` ceilings, NOT Gothic vault roof geometry, which is rendered inside `architecture()`. The 7.568-point green reduction was not proof that Gothic vault geometry owned those pixels.
- Added a separate `vault_roof` isolation capture for the two actual vaulted roof paths (rectangular canopy and adaptive vault), while leaving supports and decorative ribs intact.
- Changed adaptive Gothic vault tint from cool blue to warm grey stone. Reduced cyan contribution on rectangular vault facets while preserving amber accents.
- Kept all structural geometry, doors, earlier decoration and procedural generation.
- Automated six-pass diagnostic in option B, with the same gallery workflow.
- No claim of roof gap elimination or Windows visual verification.
