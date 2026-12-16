# v0.93.0 — Unified Gothic Architecture Phase 2

Shared deterministic wall bay layout for arches and buttresses, with vaulted roof transverse ribs stationed at corresponding bay boundaries. Removes unconditional central crossing ribs, which were disconnected from the wall structure. Portals, collision and combat are unchanged.

Verification: native C++ bay-grid tests passed; ZIP CRC checked. Full Windows game compilation and rendering not verified. Linux syntax check: blocked: /mnt/data/rff93/engine/src/sector_demo.cpp:3:10: fatal error: sector_world.hpp: No such file or directory     3 | #include "sector_world.hpp"       |          ^~~~~~~~~~~~~~~~~~ compilation terminated. .
