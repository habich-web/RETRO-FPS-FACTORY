# Cathedral doorway surface ownership investigation

Seed: 18484. Rooms: 27 and 39. Windows SDL3/OpenGL captures at 1280x720.

The original junction captures attributed 113 green pixels in room 27 (yaw 35,
pitch 30) and 1,554 of 1,555 green pixels in room 39 (yaw 325, pitch 30) to
`unscoped`, rather than the wall pass. The room 39 level view showed a green
brick rectangle where an actor should appear.

`Art` had gained two cathedral material handles, but its positional initializer
still placed styles 0 and 1 in those slots. Those handles were then overwritten.
Every ordinary atlas/sprite assignment was shifted by two, including a wall
atlas in the runner slot; crystal and arch remained zero. Named assignments
restore the intended styles 0–25, allocate every slot once, and preserve package
replacement of the three ordinary wall/floor/ceiling textures.

Correcting those assignments exposed the proper, but mismatched, factory floor
and ceiling atlases beyond the openings. Surface-owner captures identified the
remaining broad green planes as floor/ceiling submissions. These now follow
the existing cathedral-view wall material continuity. Direct entrance rooms also
retain stone when viewed from their other side, using reciprocal shared edges
or geometrically matching door records. This classification does not propagate
through the room graph. Outdoor rooms retain their existing treatment.

Actors now have an explicit orange `actor_sprite` stencil owner (7). Previously
unscoped decorative assemblies, vault blocks, and door leaves now use their
respective existing owner classes. The Python owner palette accepts the new
class without changing old colors. Pale intended geometric highlights remain;
zero texture handles and wall-atlas actor rectangles are corrected at allocation.

Validation:

- Native MSVC C++20 renderer build.
- Production Art initialization executed with recording texture allocators:
  all 30 slots, allocation ownership, package replacement, and owner IDs.
- Native threshold material tests: reciprocal and closed doors, reversed records,
  outdoor rooms, stale links, invalid indices, nonrecursive transitions,
  collapsed edges, and NaNs.
- Surface owner, green attribution, threshold floor, and texture-state checks;
  architectural integrity gate.
- Before/after BMPs, owner images, logs, executable hash, and measured comparison
  are in `reports/doorway_investigation/` (generated local evidence).

An unrelated existing source-contract failure remains in
`test_v270_surface_duplicate_vertices.py`: it expects `if(ids.size()==3)emit`,
which is already absent from HEAD's guarded final-ear implementation.

Final capture result: **zero green pixels owned by floor, ceiling, or wall in
all six views** (room/yaw/pitch: 27/35/30, 39/325/30, 27/65/22, 39/295/22,
27/35/0, 39/325/0). Remaining green belongs to decorative billboards and actor
art, including the now correctly initialized crystal. Both level views were
visually inspected. The rebuilt executable is staged in `dist/RetroFPS/`, with
its SHA256 manifest refreshed.

The cathedral-view continuity deliberately follows the preexisting wall policy:
farther ordinary interiors use stone while the camera is in a cathedral.
Direct validated entrance rooms also keep stone outside that camera context.
This is a material-only change; portal geometry and collision are unchanged.

Follow-up: the pale rectangle behind the room 39 level-view actors was a
closed door leaf, previously grouped with wall backing in stencil captures.
Door leaves now use owner 8 (door_leaf, RGB 160/120/80). Existing owner
colors are preserved; the probe requires four stencil bits and the Python
palette reports door pixels separately.

Door materials now follow cathedral camera and validated entrance-room
continuity, matching floors and walls. Previously only cathedral room kinds
selected neutral door panels, leaving factory blue panels and cyan indicators
farther into an entrance. Sliding geometry, collision, openness and locked-door
indicators are unchanged. Outdoor-only doors retain their factory finish.
At room 39, yaw 325, pitch 0, pixel (220,355) changes from RGB 43/54/69 to
59/61/64 and belongs to door_leaf. The capture contains 3,204 door pixels,
with zero green pixels in that owner. Pale geometric piers remain intentional.

Native material tests cover entrance doors, nonrecursive classification,
cathedral camera continuity, outdoor-only doors and invalid room indices.
The production Art allocation test also verifies stencil owner 8.
