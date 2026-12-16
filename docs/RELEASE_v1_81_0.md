# v1.81 — Architectural placement correction

Root-cause evidence: `drawComposedWall` was called for solid walls, but explicitly returned early on corridor (`zone==0`) and threshold (`zone==3`) faces. As a result, an existing wall-bay architecture system was never placed on those wall types. This release removes that exclusion and enables the EXISTING wall-bay geometry on all exposed corridor/threshold faces. It does not add new wall surfaces, change doors, or change roof rendering. Room/alcove placement is unchanged.

Other renderers already draw features on exposed walls; therefore this is a specific fix, not proof that all missing architecture is resolved. The user must visually confirm. Source-level tests do not constitute an MSVC build or visual verification.
