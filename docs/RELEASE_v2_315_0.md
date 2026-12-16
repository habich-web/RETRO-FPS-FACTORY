# v2.315.0 — Portal header masonry closure
Corrected an architectural gap: portal roof skirts previously began at max(vault springline, portal lintel), leaving a potentially large unrendered band between a low lintel and high springline. The skirts now descend to the actual lintel and remain clipped to the curved roof profile. Full-height portals still skip infill. Added PORTAL_HEADER_BAND_CLOSED runtime diagnostics and regression tests.

This is a source-level geometry change. Windows gameplay appearance remains unverified until a new capture.
