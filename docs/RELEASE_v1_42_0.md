# v1.42.0 — Shared-vertex vault optimization

Previous: 36×36×4 = 5,184 lighting evaluations per chamber.
Current: 37×37 = 1,369 evaluations per chamber (~73.6% fewer).
Rendering still emits 1,296 quads; GPU draw-call count and triangle count are unchanged.
Existing v1.41 test marker assertions about the old inline vertex lambda may need updates.
No Windows compiler or visual runtime verification has been performed.
