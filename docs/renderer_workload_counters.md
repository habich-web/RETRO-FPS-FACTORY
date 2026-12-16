# Renderer workload counters

Run the sector FPS benchmark with `--benchmark-seconds 10 --seed 12345` or
`RETRO_FPS_BENCHMARK=1`. `retro_fps_sector_fps.csv` retains its existing timing
columns and appends:

- `average_gl_submissions`, `max_gl_submissions`: mean and peak immediate-mode
  OpenGL begin/end batches per frame, including world, sprites, weapon, HUD,
  benchmark overlay and controls. A batch counts once even when empty.
- `average_architectural_primitives`, `max_architectural_primitives`: mean and
  peak complete quads and triangles submitted within room architecture scopes
  (floors, ceilings, walls, portals, roofs and decoration), plus polygonal
  assembly meshes and sliding door panels. Each quad counts as
  one primitive, independently of batching. Lines and sprites are excluded.

Counters reset before each frame's render and aggregate over the same completed
frames as render submission timings in each five-second FPS sample. These are
CPU submission counts before GPU clipping, depth testing and face culling, not
visible pixel counts. No GPU synchronization or geometry audit is required.
Compare identical seeds, viewpoints, resolution and settings; moving the camera
or opening the controls can change the workload. Counters run independently of
the capped, opt-in primitive provenance audit.

Each sample includes only completed frames, with the same frame denominator for
timings and workload counts. Exiting flushes any remaining partial sample, so
short benchmark runs retain all measured frames. The console FPS summary also
reports average/peak submissions and architectural primitives for each sample.
