# v1.60.0 — Cathedral atmosphere and distance readability

Fog formerly reached full opacity at 30 world units, although the renderer retained tiles out to 36 units and some cathedral roof anchors farther still. This release shifts linear fog to 16–48 units and matches the background clear color to the palette-dependent fog tint, reducing abrupt distant color discontinuities. This is a renderer-only visual change; no collision, gameplay, or generation changes.

Verification: focused source-level contract and ZIP integrity. Native Windows compilation, in-game image quality, performance and complete regression suite remain unverified.
