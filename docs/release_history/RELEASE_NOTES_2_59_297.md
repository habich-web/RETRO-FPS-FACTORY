# v2.59.297 — roof backing elevation consistency

Owned roof backing now samples the actual procedural ceiling elevations at all four corners instead of using a hard-coded height. Both near and extended roof rendering use the same function. This targets geometric height discontinuities; actual Windows visual acceptance is still required.

Source checks do not establish that black gaps are fixed.
