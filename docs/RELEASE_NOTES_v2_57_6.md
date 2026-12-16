# v2.57.6 — SDL3 test library install repair + automatic timing

The v2.57.5 Windows log showed that `SDL3-shared` compiled successfully but `cmake --install` failed because `SDL3_test.lib` was missing. Build both `SDL3-shared` and `SDL3_test` targets before installing, without enabling SDL test executables. Reuses existing Ninja object cache.

`tools/build_timing.py` records build and quality-gate wall-clock seconds, success/failure and UTC timestamps in `reports/build_timing_latest.json` and append-only `reports/build_timing_history.jsonl`. Timers run even on failed commands. Build timings include SDL3 preparation, engine compilation, game generation and built-in build regressions. Quality-gate timings are separate. Launch/play time is not counted.

Windows compilation, successful SDK installation, and real-world speedup require testing on user's Windows computer. No renderer/gameplay changes.
