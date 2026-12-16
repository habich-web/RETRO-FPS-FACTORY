# v2.59.280 — proportional Gothic bay and articulated stonework

* Scale support height to room headroom (clamped 1.78–3.65 world units) rather than forcing a short 1.78-unit gateway in every room.
* Keep existing ceiling, doorway, wall, room-center, overlap and A/B placement protections.
* Add paired engaged vertical shafts, staggered capital courses, a narrow pointed crown relief and a raised keystone crest.
* All new details stay inside the prevalidated support/crown envelopes. No new collision or portals are introduced.
* Source-level regression tests added. Visual improvement on Windows remains **not verified** until screenshots are examined.

Known limitation: these remain freestanding offset assemblies rather than true load-bearing wall/ceiling topology; additional wall-integration work will require dedicated geometry and clearance tests.
