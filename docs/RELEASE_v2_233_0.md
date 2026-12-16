# v2.233.0 — Portal key support gating

- Gate the first-course central keystone on successful placement of both portal shoulders, avoiding an unsupported floating center stone when either shoulder fails.
- Require both upper tracery pieces to be placed before the crown spacing logic treats the pair as a completed tracery assembly.
- Preserve the rest of the portal, roof, collision, and procedural generation logic.

Verification: targeted source regression and ZIP integrity. Windows build and gameplay visuals not verified.
