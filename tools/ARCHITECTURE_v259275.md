# v2.59.277: room-oriented Gothic assemblies

- Polygonal assembly axis follows the longest room boundary (canonical direction).
- Both support centers, the masonry crown and keystone now share one OpenGL model transform.
- Existing clearance envelopes and A/B hidden-placement reservations remain in world space.
- No collision topology or door placement is modified.
- A/B screenshots remain necessary to determine whether this increases visible pixel coverage.
- Source-level regression: tests/test_v259275_oriented_arch.py.
- Historical test_v259249_assembly.py has a fixed version assertion, and test_v259263_gothic_assembly.py expects obsolete v2.59.263 dimensions; those legacy direct tests fail even though their source contracts were superseded. Do not claim a full Windows quality-gate pass without a native run.
