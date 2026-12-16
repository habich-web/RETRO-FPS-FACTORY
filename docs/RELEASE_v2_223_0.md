# v2.223.0 — Primary rib / roof mesh alignment

The primary Gothic rib clearance now samples the actual tessellated vault surface via bilinear interpolation of the 37x37 shared roof vertex grid, instead of sampling only the analytic vault-height equation. This reduces mismatch between rendered roof geometry and decorative rib geometry at roof cell boundaries. All previous systems are retained. The regression test checks source wiring; visual effect and Windows compilation remain unverified.
