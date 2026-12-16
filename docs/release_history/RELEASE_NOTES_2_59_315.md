# v2.59.315 — Actual submitted wall-band coverage audit

Roof-ray capture now enables the wallQuad submission audit and compares each depth-clear blocked-wall ray against the exact submitted wall-band coordinates and interpolated vertical extent. `ROOF_RAY_SUBMITTED_COVERAGE` reports same-wall band count, ray-band hits, nearest vertical gap, audit status and depth-clear status. This is a CPU-space correlation of actual wallQuad calls, not proof of GPU raster coverage. No gameplay geometry changes. Windows build and visual correctness not locally verified.
