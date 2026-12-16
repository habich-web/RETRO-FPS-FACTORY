# v2.64.0 — Architectural Render-Pass Attribution

The previous nine-view color audit showed up to 18.726% green pixels, but could not identify the responsible renderer. This release adds a matched-camera architecture pass isolation capture to the existing one-command screenshot workflow. Normal gameplay and all ten regular views are unchanged. An eleventh, diagnostic-only BMP renders the room 27 junction with the decorative architecture pass suppressed, and `cathedral_pass_attribution.json` compares green coverage and changed pixels. This distinguishes architectural decorations from walls, doors, ceiling textures and lighting without asking for another manual A/B test. All prior decorations are preserved in normal rendering.

This is an evidence-gathering milestone, not a verified repair of green materials or triangular gaps. Windows compilation and runtime screenshots are unverified.
