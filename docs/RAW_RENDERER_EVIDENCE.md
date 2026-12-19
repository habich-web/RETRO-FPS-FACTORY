# Optional renderer benchmark evidence export

The existing sector renderer regression tool measures fixed initial-state yaw
frames with seed, viewport, frame times and submission counts. Its default
JSON output and regression thresholds remain unchanged.

For an explicitly selected trusted Windows Release executable, the automated
benchmark runner can now supply both optional arguments to `record` or
`check`:

- `--raw-evidence-dir`: a new directory, separate from executable and JSON
  report paths. Existing directories are rejected.
- `--source-revision`: the full lowercase 40-hex source commit SHA, independently
  obtained from the build. This is a declared identity, not attested by this tool.

Example (for automation authors; paths and source revision are placeholders):

```text
python tools/performance_regression.py record --exe PATH_TO_RELEASE_EXE --out report.json --raw-evidence-dir raw-baseline --source-revision FULL_SOURCE_COMMIT_SHA
```

For each seed/repeat, the exact validated native CSV bytes are preserved under
`seed-N/repeat-NNN/frames.csv`. The top-level `manifest.json` is published only
after successful capture of every sample, stable viewport and repeat context,
and matching pre/post executable SHA-256. It lists the source revision, binary
digest, raw file path/hash/byte count, seed, repeat, viewport, reported device
and camera/context, frame and warmup counts. Capture is bounded to 16 MiB per CSV
and 256 MiB total. A failed/interrupted capture may leave earlier valid samples
for diagnosis but will not produce the final manifest. Never reuse old
directories. A detected A/B regression does not delete the candidate evidence.

**Classification is renderer-benchmark, not gameplay.** A complete manifest
does not authenticate its producer or prove comparable hardware, whole-game
completion, collision, visual quality, or a particular FPS improvement. The
existing comparison and cathedral gates remain required; real player/engine
attempt counters and screenshots must be captured separately if performing
full gameplay evaluation. Do not copy fabricated gameplay counters into the
renderer-only evidence. No network, external dependency, or automatic upload
is introduced.

Regression coverage: `python -m unittest discover -s tools -p "test_agent_raw_renderer_evidence.py" -v`.
The existing Windows workflow discovers the new test file through its unchanged
agent regression test pattern. Local tests use synthetic executable responses;
native Windows gameplay evidence and required full CI are still separate gates.
