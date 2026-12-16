# Cathedral FAST_DEV behavior regressions

The seven historical entry points remain selected by `tools/fast_dev.py`.
Their old release pins, helper-call counts, retired facade coordinates and
comment assertions have been replaced with compiled probes of current code:

| Entry point | Behavior checked |
| --- | --- |
| v25942 renderer scope | Batched textured molding, edge ownership, overhead clearance, corner volumes, visibility and distance gates |
| v25941 visual geometry | Ceiling/facade ownership and molding submission |
| v259227 pointed roof | Pointed profile, sealed perimeter, headroom, ceiling and facade ownership |
| v259219 overlap ownership | Molding corner volumes, facade ownership, door/portal exclusions, bearings and arch continuity |
| v259217 cathedral renaissance | Current bearing/arch geometry and exclusive facade ownership |
| v259212 coffers materials | Actual canopy quads, stone atlas, UVs, winding, bounds and complete non-overlapping coverage |
| v259206 visible vaults | Same actual canopy coverage and material checks |

`tests/cathedral_behavior.py` compiles production ownership functions and
render blocks into `cathedral_fast_dev_probe.cpp` with a recording GL sink.
It includes the production geometry and sector headers directly. Source block
anchors select code to execute; they are not pass criteria. Missing anchors,
compile errors and runtime assertions all fail the check. This avoids an SDL
window or GPU requirement while exercising the current batched implementation.
The cache lives under the system temporary directory and is keyed by generated
source, included production headers and compiler command. No repository build
artifacts or downloaded dependencies are needed by the tests.

Run from a native C++20 build environment (clang++, g++ or MSVC cl on PATH), or
set `CXX` to a compiler command. Ordinary Windows shells also discover installed
MSVC C++ build tools with `vswhere` and load `vcvars64.bat` in a child process.
For Windows paths in CXX, use quoted forward
slashes, for example `"C:/toolchain/zig.exe" c++`.

```
python tools/fast_dev.py --group architecture
python tests/test_cathedral_behavior_regressions.py
```

The negative controls mutate temporary copies of production code. Each must
compile successfully and fail a geometry assertion: wrong atlas, flattened
profile, overlapping molding corners, missing door exclusion, detached bearing.
Compiler and environment setup errors cannot satisfy a negative control: the
failure must come from the probe executable and include its assertion diagnostic.
Canopy checks cover translated footprints, different widths, elevated floors
and heights from the minimum supported vault to monumental rooms.
Production files are never mutated by these tests. Historical version pins are
removed; the existing executable-identity FAST_DEV check remains selected.

These are CPU geometry/submission checks, not native SDL runtime, screenshot,
performance or release approval. The separate package-integrity failure for
missing `tools/build_timing.py` is outside this repair.
