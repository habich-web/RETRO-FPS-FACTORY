# v2.59.270 — larger Gothic assembly silhouette and A/B reservation consistency

* Increase pier separation and height, arch voussoir span and depth, with all three footprint envelopes updated to match.
* Reject assemblies whose enlarged crown exceeds the room ceiling.
* Fix A/B comparison invariance: hidden assemblies now reserve support envelopes just like visible assemblies, preventing downstream placements from changing between modes.
* Do not infer visual success from source tests; verify through Windows A/B screenshot pixel comparisons.
