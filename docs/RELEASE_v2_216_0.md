# v2.216.0 — Lierne clearance correction integration

Fixed a real renderer defect: the quarter/midpoint/three-quarter width-aware clearance correction was calculated but discarded. Both endpoints now receive the same correction, preserving slope and preventing the previously unhandled roof penetration. Existing course-wide lift remains applied.

This is a targeted source repair, not a 25x milestone. Windows gameplay visuals are not verified.
