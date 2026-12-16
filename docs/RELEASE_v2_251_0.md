# v2.251.0 — Cathedral boss footprint and support continuity

- Check 24 angular points on both inner and outer rings of the boss footprint instead of only 16 outer points.
- Validate support corridors at both endpoints as well as intermediate positions, including their full width.
- Prevent narrow room-boundary intrusions from qualifying as connected ceiling supports.

These checks can reject unsafe details; they do not fill existing ceiling holes. Windows gameplay rendering is not verified.
