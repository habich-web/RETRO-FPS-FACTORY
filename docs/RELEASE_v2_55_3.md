# RETRO FPS FACTORY v2.55.3 — Native test diagnostics hotfix

## Scope
- Preserve the v2.55.2 game engine and generator behavior.
- Add five visible diagnostic stages to `sector_factory_tests`.
- Use a unique temporary export path to avoid stale files and concurrent-run collisions.
- Replace exception-prone `file_size` checks with explicit error reporting.
- Catch standard exceptions and print their messages instead of allowing an opaque test abort.

## Verification
- Source-level C++ factory test compiled and passed under GCC 14.2 on Linux.
- AddressSanitizer and UndefinedBehaviorSanitizer build of the same test passed.
- Windows/MSVC execution is not available in this environment and remains unverified.

## Important limitation
The previous Windows log identifies `sector_factory_tests.exe` as the failing test but does not include the failing assertion or exception. This release improves diagnostics so the next Windows run should identify the failing stage or filesystem operation. It does not claim that the original Windows-specific failure has already been reproduced or conclusively resolved.
