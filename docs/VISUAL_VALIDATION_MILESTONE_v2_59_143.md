# Visual validation milestone — v2.59.143

This release changes the evidence workflow, **not** the cathedral renderer. It is not a visual-quality upgrade.

- Eight deterministic Windows BMP views are assembled into `reports/cathedral_visual_contact_sheet.bmp` (4 × 2, 1280 × 360).
- Each view has dimensions, SHA-256, sampled mean BGR and sampled color diversity in `reports/cathedral_visual_evidence.json`.
- The one-click ZIP includes the contact sheet and visual evidence JSON as well as the eight original BMP captures.
- Missing screenshots fail the evidence stage; the package remains clearly marked incomplete when capture fails.
- Optional `--baseline <folder>` allows comparing the eight identically named baseline BMP images by mean absolute channel difference. This metric detects change but cannot establish that an image improved.
- **Blocked:** whether geometry changes appear in Windows gameplay; whether dramatic orange/blue lighting or cathedral scale meets the reference. These require review of real screenshots.
- Next release must focus on the largest observed visual gap, and verify the actual screenshot difference before claiming visual progress.
