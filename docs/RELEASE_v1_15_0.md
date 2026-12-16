# RETRO FPS FACTORY v1.15.0 — Cathedral Bay Stability

Scope: targeted architectural geometry reliability update, not a visual overhaul.

- Corrected non-finite and negative cathedral wall-span handling in the shared bay layout helper.
- Avoids unsafe floating-point-to-integer conversion for NaN, infinities, and huge spans.
- Preserves the 1–3 bay architecture and the previous thresholds for normal valid spans.
- Added native C++ boundary and non-finite regression tests.
- Original future-roadmap document and all other source files retained unchanged.

Verification: local native C++ geometry test and ZIP CRC checks. Windows MSVC/SDL3 build, rendering, visual quality, and gameplay remain NOT VERIFIED. No claim that cathedral visual glitches are resolved.

Next visual milestone: user screenshot/video from Windows v1.15.0; inspect cathedral vaults, doors, portals, arches, and pilaster seams before choosing the next renderer change.
