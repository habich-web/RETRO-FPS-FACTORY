# Renderer performance regression comparison

Build the Release `retro_fps_sector_demo` target. Record a baseline before the
change, then record the candidate on the same machine, GPU/driver, display and
power settings, with other GPU workloads closed:

```powershell
python tools/performance_regression.py record --exe dist/RetroFPS/retro_fps_sector_demo.exe --seeds 1 42 12345 --out reports/perf_baseline.json
# Rebuild the candidate, then repeat the identical command:
python tools/performance_regression.py record --exe dist/RetroFPS/retro_fps_sector_demo.exe --seeds 1 42 12345 --out reports/perf_candidate.json
python tools/performance_regression.py compare reports/perf_baseline.json reports/perf_candidate.json --out reports/perf_comparison.json
```

For subsequent builds, collect and gate in one command using the baseline's seeds,
frame count and repeats automatically:

```powershell
python tools/performance_regression.py check reports/perf_baseline.json --exe dist/RetroFPS/retro_fps_sector_demo.exe --candidate-out reports/perf_candidate.json --out reports/perf_comparison.json
```

`check` saves the candidate measurements even when comparison fails, and returns
the same exit codes and accepts the same percentage thresholds as `compare`.
The baseline, candidate output and comparison output paths must differ. Unsupported
workloads, invalid report metadata and noncanonical or out-of-range seeds are
errors, including when both input reports contain the same invalid values.

Each seed runs three times in fresh processes. Each run warms up for 60 frames,
then measures 360 frames rotating once from the initial spawn. Input and simulation
are bypassed; animation is fixed at zero. The benchmark renders at the actual
1280x720 window pixel size with VSync disabled. Avoid interacting with its window.
The JSON retains all run averages and uses their median for each seed/metric.
`--frames`, `--repeats` and `--timeout` customize collection; use identical settings
for both reports. Failed processes, missing or malformed samples fail collection.

Comparison exits 0 on pass, 1 on regression, 2 on errors/incompatible workloads.
The default allowed increases are 10% for frame time, 0% for GL submissions and
0% for architectural primitives. Override with `--frame-percent`,
`--submission-percent` and `--primitive-percent`. Each seed is gated independently.
Reports must have matching seeds, viewport, frame count, repeats and workload.
A zero baseline passes only when the candidate is also zero.

Frame time measures CPU wall time around render and swap; it includes driver and
swap overhead and is not GPU execution time (there is no forced GPU synchronization).
GL submissions count immediate-mode begin/end batches. Architectural primitives
count complete submitted quads/triangles in architecture scopes before GPU culling;
they are not a count of all HUD/actor primitives or visible pixels. This workload
covers spawn views across a complete yaw rotation, not moving gameplay or AI cost.
Keep representative seeds in the suite and retain baseline JSON with the build
revision and machine details in your CI artifacts. Diagnostic rendering environment
variables and packaged game overrides must be identical between collections.

Run tool tests with `python -m unittest discover -s tests -p test_performance_regression.py`.

The sector executable logs the OpenGL vendor, renderer/version, actual drawable
resolution, swap interval, generated level seed, spawn room, coordinates,
yaw/pitch and FOV once before benchmark timing. The collector retains this
context per seed and refuses a comparison when two recorded contexts differ.
Reports from older binaries can still be compared, but
`benchmark_context_verified: false` identifies the missing/unknown evidence.
These values identify the device and workload; they do not prove GPU execution
time or a speedup on the player's hardware.

The sector canopy cache reuses the normalized 32x32 panel lattice, profile
factors, tint and facet sample inputs. Room heights, actual positions, lighting,
winding and materials remain live. CPU geometry probes must match the former
profile at all grid and facet samples; Windows visual sweeps and measured
same-machine regression reports remain required.

The sector door-render index validates reciprocal edge geometry once per door per frame, rather than rescanning all door records for each wall and threshold. It preserves the first valid owner in original order, every Gothic threshold association, and the live animated door object. The ownership probe compares the index against the former wall scan, including malformed and duplicate records and topology changes. This reduces repeated CPU ownership checks, not geometry or draw submissions; measured FPS benefit is not yet verified.

The full untextured canopy springline now streams 128 original quads as one draw submission (127 fewer per eligible room). Recessed threshold joints likewise use one submission when valid, preserving the original per-quad reference path, vertex order, color, UV, material and geometry. The extracted production-code mesh probe compares the exact streams and counts, including malformed slope data. Native visual evidence and same-device timings remain required.

### Sector wall-grid lighting (issue #100)

The opaque tessellated wall now computes the existing lighting/relief color once per
shared grid vertex, retaining two stamped columns only within a single wall draw.
The uncached reference mode uses the identical color formula, vertex order, texture
coordinates and primitive count. For a full 48 x 30 cell wall this represents
1,519 instead of 5,760 shade evaluations (73.6% fewer evaluations, not measured FPS).
The production-code probe compares complete vertex/UV/color streams for lit/unlit,
basalt/industrial, normal/flat and reversed sloped walls, validates cache stamps and
future oversized row fallback. Native Windows and same-machine FPS measurement are
separate required checks.

### Persistent sector wall meshes (issue #100)

Large wall batches now retain an exact CPU mesh (positions, UVs and relief/lamp
colors) across renders of the same level. Exact bit-pattern keys cover clipped
geometry, cut positions, material/probe flags, base color and all active room
lights. Changed geometry or light values cannot reuse an old mesh; factory/level
changes release the cache. A 1,000,000 reserved-vertex and 8,192-entry cap bounds
storage; small or over-budget walls retain the rolling-column path. All vertices
still pass through the original audit, GL and submission counters, and the
reference renderer bypasses this cache. Regression captures compare the exact
reference stream to first and subsequent cached draws and verify light/probe/
geometry invalidation and capacity handling. No measured FPS uplift is claimed.

### Combined sector release candidate (issue #100)

The canopy lattice and frame-scoped ownership cache are enabled together with
the persistent wall mesh cache. The CPU probe retains both ownership invalidation
and lattice equality checks. Verbose portal audits now run only with
`RETRO_FPS_PORTAL_AUDIT=1`; the cathedral sweep explicitly enables it, while
normal gameplay and performance benchmarks do not emit repetitive portal traces.
No speedup is claimed until comparable Windows hardware measurements pass.
