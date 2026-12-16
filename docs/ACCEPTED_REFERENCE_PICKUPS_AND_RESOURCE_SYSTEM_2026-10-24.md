# RETRO FPS FACTORY — Accepted Pickup Items & Resource System Reference
Date: 2026-10-24
Status: ACCEPTED ASPIRATIONAL DESIGN TARGET; NOT IMPLEMENTED OR VERIFIED BY THIS DOCUMENT

## Reference hierarchy and preservation
Add **RIFT ASSAULT — PICKUP ITEMS** concept artwork as an accepted supplementary visual and functional target. Preserve existing accepted architecture/graphical quality references, the 18-weapon concept artwork, and the 43-enemy concept roster. Concept counts and images are aspirational, not an implemented feature list or verified gameplay. The artwork itself is not embedded in this addendum; keep its original asset and provenance separately when available.

## Pickup taxonomy
- Health/survival: small health, large health, mega health, soul orbs.
- Armor/protection: armor shards, armor vests, power armor, temporary barriers.
- Firearm ammunition: bullets, shells, rockets, energy cells.
- Elemental ammunition: canisters, elemental cells, elemental variants.
- Specialized ammunition: gravity cores, portal shards.
- Arcane resources: runes, souls, arcane crystals.
- Melee resources: melee energy cores, blade chargers, rare melee enhancements.
- Progression: colored keys, access cards, objective items.
- Power-ups: berserk, speed boost, invisibility, damage multipliers, regeneration.
- Collectibles: lore scrolls, secret tokens, rift fragments, rare upgrades.

## Reusable data contracts (planned)
Define `ResourceDefinition` (id, category, capacity, stack amount, rarity, theme, icon/HUD key); `WeaponResourceContract` (weapon id, basic attack mode, primary/secondary resource IDs, consumption, regeneration/durability, reserve/capacity); `PickupDefinition` (resource/upgrade effect, amount, rarity, spawn eligibility, feedback assets); `EncounterSupplyBudget` (difficulty, enemies, expected consumption, guaranteed minimum supply); `ProgressionRequirement` (key/objective id, placement and reachability constraints). All references must resolve in the generated manifest.

## Generation invariants / acceptance tests (planned)
1. Every generated weapon's required resource exists in the manifest, or its basic attack is genuinely free; melee special attacks may use rechargeable energy/durability.
2. Every consumable resource needed to complete a level has reachable, appropriately timed supply, accounting for starting inventory, enemy drops, and guaranteed pickups.
3. Inventory limits and HUD indicators agree with resource definitions; no negative stock, impossible overflow, or unrecognized resource IDs.
4. Key and objective items are reachable before the locks/objectives they gate; secrets are optional, not required to avoid softlocks.
5. Difficulty/encounter budgets determine health, armor, ammo, and rarity placement; use seeded deterministic tests plus diverse seed sweeps.
6. Pickup interactions, save/load, respawn rules, effects, sound, animation and multiplayer semantics (if introduced) receive regression tests.
7. Original sprites, animation, sound, color coding, rarity, and thematic identity are generated per game; keep readability at 1990–1995-inspired pixel scale with modern enhancements.
8. Maintain asset provenance and originality reviews; do not copy distinctive third-party art.

## Milestones (sequencing, not fixed version promises)
- **Current priority:** continue cathedral geometry reconstruction, integrity checks, architectural quality, and Windows visual acceptance. No pickup implementation is required in this phase.
- **Foundation:** implement resource schemas, weapon-to-resource dependency validation, seeded supply placement, and HUD inventory contract; automated tests before art expansion.
- **Playable showcase:** integrate RIFT ASSAULT pickup interactions, balanced ammo/health/armor, keys, upgrades, feedback and original thematic sprites.
- **Polish:** rare collectibles, secrets, procedural visual variations, audio/animation/VFX and difficulty-based resource pacing.
- **Generalization:** reskin and rebalance the same generator for distinct original FPS worlds, not hardcoded RIFT ASSAULT.

## Release discipline
This is a documentation-only addendum. It changes no renderer, game logic, or existing test files. Do not claim any pickup type is implemented or visually verified solely because it appears in a concept image or roadmap.
