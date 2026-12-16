# v1.71.0 — Cathedral rib-to-vault alignment

Extend decorative vault ribs from +/-3.75 to +/-4.42 world units, nearly reaching the +/-4.475 soffit perimeter. Segment top heights now sample both endpoints and the midpoint, using the most ceiling-ward height to ensure the entire flat stone segment overlaps the curved soffit. This addresses the disconnected rib ends and midpoint-only ceiling attachment observed during source review. The existing single-axis rib layout and decorative-only collision policy remain unchanged.

Verification: focused v1.71, updated v1.70, and v1.69 source tests, ZIP integrity. Windows build, gameplay and actual rendered appearance unverified.
