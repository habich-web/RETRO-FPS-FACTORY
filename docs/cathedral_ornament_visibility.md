Cathedral ornament visibility uses tile-center horizontal camera distance in
world units. The renderer and native regression test share the policy in
`engine/include/architectural_visibility.hpp`.

| Ornament pass | Inclusive maximum distance |
| --- | ---: |
| Roof corridor fascia | 20 |
| Wall etching | 24 |
| Wall relief, props and light ribs | 24 |
| Secondary facades | 32 |

Each pass also uses the expanded camera frustum. Detail within 8 units survives
directional rejection while turning. Looking nearly straight up or down disables
directional rejection but retains distance thresholds. Architecture diagnostics
and geometry probes bypass both tests within the existing world draw region.
Exposed-face and seam eligibility checks still apply. Structural wall, power-bay,
superstructure, floor, ceiling and roof-backing submissions remain independent.

Wall etching additionally rejects back-facing exposed faces using camera
position and each face's outward normal, with a 0.05-unit grazing guard covering
the projecting lines. Within 8 units and in diagnostics, all exposed faces
survive this test. Enclosed faces remain suppressed. This test never changes
roof ownership, chamber anchors, backing or corridor seam eligibility.

Reproduce with a configured CMake build with `BUILD_TESTING=ON`, from a Visual
Studio developer command prompt (replace the build directory if needed):

```bat
cmake --build tools/cache/build_msvc_nmake --target architectural_visibility_tests retro_fps
ctest --test-dir tools/cache/build_msvc_nmake -R "^architectural_visibility_tests$" --output-on-failure
```

The test requires no SDL window, GPU, assets, random seed or timing assumptions.
Assertions remain enabled in Release builds. It checks the representable values
immediately inside and outside each squared-distance threshold, exact inclusive
boundaries, near/rear visibility, diagnostic bypass, overhead views, invalid
distances and the projected frustum across multiple pitches and aspect ratios.
