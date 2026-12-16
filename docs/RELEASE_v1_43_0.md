# v1.43.0 — Historical test audit reliability

- Bound each historical Python source test to eight seconds by default; report timeouts separately.
- Emit a version-specific machine-readable report with actual test outcomes.
- Update the Windows launcher version banner.
- Add a regression test for audit and launcher contracts.
- No intentional renderer, gameplay, or procedural content changes.
- Historical assertions tied to older version banners/source comments are retained for investigation, not masked.
- Native Windows compilation and in-game visual performance are not verified here.
