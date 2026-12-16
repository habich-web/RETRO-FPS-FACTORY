# v2.374.0 — JSON manifest serialization repair

Fixed a literal backslash-n appended after the manifest JSON in the quick ownership capture workflow, which caused JSONDecodeError: Extra data on Windows. Added a regression test that executes the actual capture function with mocked captures and audit, and parses the manifest with the standard JSON decoder. Windows runtime remains unverified.
