# v2.249.0 — Wall rib attachment and ceiling bounds

- Decorative diagonal limestone beads now require the underlying wall-to-center rib to complete all 24 stone courses; prevents an unsupported bright decorative line.
- Curved-rib preflight now rejects any course above the owning room ceiling, preventing protruding arches in low-headroom cathedral rooms.
- Keeps all existing cathedral roof and doorway logic.

Verification: source regression and ZIP integrity. Windows runtime visuals not verified.
