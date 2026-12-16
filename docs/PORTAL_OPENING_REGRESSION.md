Portal opening regression
=========================

`portal_opening_regression` is a native C++20 CTest target linked to
`rff_sector_game`. It needs no rendering context. Build it with the normal
Windows CMake build, then run:

```
ctest --test-dir tools/cache/build_msvc_nmake -R "^portal_opening_regression$" --output-on-failure
```

The fixed corpus contains seeds 0–199, 0x12345678, 0x80000000,
0xfffffffe and 0xffffffff. Each world is generated twice, and each game is
created and fully opened twice. Exact signatures compare room geometry,
slopes, aperture limits, reciprocal neighbors, materials and spawn/goal data.

Indoor boundaries touching cathedral rooms must have width at most 3.2 m
and height at most 3.6 m above the highest aperture floor/sill. Ordinary
room seams and outdoor connections intentionally have no such size limit.
Each applicable directed boundary is checked before and after opening doors.
Every seed must contribute portal coverage in both phases. Height limits are
also checked exactly at aperture endpoints and all floor/sill profile
intersections, so a narrow oversized region between samples cannot escape.
Nine lateral samples cover the usable width, including both jambs with a
0.22 m player-radius inset. Both travel directions must provide 1.65 m
standing clearance through a 0.6 m crossing, using collision samples,
actual slide movement and a standing-height ray. Reciprocal aperture
geometry and limits must agree. Failures identify seed, phase, room, wall,
neighbor and violation; they remain enabled in Release builds.

Synthetic controls require rejection of excessive width, excessive height,
an oversized height between samples on crossing sloped floors, mismatched
reciprocal bounds, low headroom and a jamb-side collision obstacle that leaves
the center clear.
The limits are deliberately independent of the production generator.
This checks world collision/ray geometry; it does not inspect rendered trim
meshes or actor congestion.
