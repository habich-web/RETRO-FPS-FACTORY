# v2.59.274: native regression concurrency

- The native regression suite still runs all registered CTest tests, now with bounded concurrency (`CTEST_PARALLEL_LEVEL=4`). Override with `RFF_CTEST_PARALLEL` if diagnosing shared-resource contention.
- The five seeded-world validation processes are independent and now execute with up to three workers. The report preserves the original seed order and fails if any validation fails.
- Existing Python test caching and quality gate remain unchanged. No test is silently skipped.
- Full Windows timing improvement and potential test interactions require a Windows run; source-only verification cannot establish runtime speedup.
