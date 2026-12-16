# v1.76.0 — Vertical wall backing depth fix

The solid-wall rendering path draws full opaque textured walls and then decorative Gothic relief on top. Some relief lies only 0.003–0.008 units forward of the wall; insufficient depth separation can cause flat surfaces to win in the depth buffer, especially on oblique views. This release applies a positive polygon depth offset ONLY while drawing the ordinary wall backing, and restores state before wall-mounted cathedral, Renaissance and other relief geometry. It does not remove collision walls, and it does not modify ceiling ownership.

This is a plausible correction for the reported flat wall concealment, not a verified root cause. If the startup-only behavior persists, capture a short startup recording to identify the responsible render phase.

Validation: focused source contract, archive integrity. Windows build and actual visual outcome not verified.
