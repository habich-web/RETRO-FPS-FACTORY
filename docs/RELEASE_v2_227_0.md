# v2.227.0 — Cathedral geometry input hardening

- Reject non-finite vault coordinates before mesh elevation evaluation.
- Reject non-finite room height inputs and cap extreme spans before generating roof profile.
- Bound arch course counts to avoid pathological procedural inputs.
- Added executable C++ geometry invariant test.
- No claim of Windows visual verification.
