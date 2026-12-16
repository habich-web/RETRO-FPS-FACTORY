# Cross-release build acceleration (v2.57.5)

The first build of each extracted release uses a shared, versioned SDL3 SDK in `%LOCALAPPDATA%\RetroFPSFactory\build-cache`. Override with `RFF_SHARED_CACHE_ROOT` to choose another persistent location.

The SDK is keyed by SDL3 version, Visual Studio installation and toolset, and CMake generator/make program. The SDK is installed only after successful compilation and validated by required SDL3 files. A fresh machine still needs one full SDL3 compilation and network access. Subsequent releases using the same toolchain reuse the SDK. Existing release-local engine compilation remains incremental.

The cache is not an antivirus workaround; executables are still built and checked normally. Failed SDK preparation blocks the build. No prebuilt binary is downloaded from an unverified source.

Test plan on Windows: build once in v2.57.5; build again unchanged; extract next release and build; inspect `SHARED SDL3 CACHE HIT` and total wall-clock times. Run `START_HERE.bat` option 5 for full quality gate. Native runtime and graphics require actual Windows verification.

SDK install repair: explicitly enable `SDL_INSTALL=ON` in the FetchContent bootstrap and configure command.
