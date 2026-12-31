# Build from source

Use Windows x64, Visual Studio 2022 with Desktop development with C++, the Windows SDK, .NET Framework 4.x C# compiler and Python 3.12 x64. GitHub Actions uses `windows-2022`. `vswhere` locates the C++ toolchain; no developer-specific installation or Steam path is required.

From the repository root:

```powershell
python -m pip install -r requirements-tests.txt
./scripts/build.ps1
```

The build compiles the native DLL with its VERSIONINFO, runs native/Lua/packaging fixtures, fetches and verifies the pinned UE4SS archive, packages the seven allowed payload entries, compiles the installer, runs 34 installer assertions plus layout validation, and verifies the exact embedded resource and product metadata. Outputs are in `dist/`; intermediates and disposable test fixtures are in `.build/`. Neither directory is committed.

The build performs no game installation and starts or stops no game. Installer fixtures launch one console sentinel process to test refusal while a selected game-like process is running; it is not the game. Native tests execute generated callbacks and actual guarded leaf getter bytes in a synthetic memory image, not a live game.

## Offline upstream archive and optional game check

Download `UE4SS_v4.0.0.zip` from the [official release](https://github.com/UE4SS-RE/RE-UE4SS/releases/tag/v4.0.0). Pass its local path to avoid downloading it again:

```powershell
./scripts/build.ps1 -RuntimeArchive '<path-to-official-archive>'
```

Every cached/downloaded archive must match `dependencies/ue4ss.json`, including the five individual upstream file hashes. No arbitrary extraction or alternative mirror is used. Do not check the archive into this repository.

To test the positive SHA-256 match against your own supported installation, use `-GameExe '<path-to-Backrooms_V0-Win64-Shipping.exe>'`. Without it, only that positive proprietary-file check is explicitly skipped; synthetic guards, mismatch refusal and all patch-path fixtures still run. The shipping runtime always requires the full supported hash regardless of how tests were invoked.

## Signing order

`./scripts/build.ps1 -Phase Native` builds/tests the native helper. After approved signing, `./scripts/build.ps1 -Phase Installer -NativeDll '<path-to-signed-helper>'` embeds that exact signed DLL into a new installer and repeats the installer/payload checks. Then sign the final installer and verify its signature and embedded bytes. Never sign an outer installer while leaving a different helper embedded inside it.

The prepared GitHub signing workflow performs both requests with manual SignPath approval and trusted-publisher checks. It stays gated until setup and approval are complete. Details are in [SIGNPATH_SETUP.md](docs/SIGNPATH_SETUP.md). Do not publish the `.build/` signing inputs as verified signed releases.

## Reproducibility and versions

This is a verifiable source build, not a claim that arbitrary Visual Studio/Python versions produce byte-identical files. ZIP entry ordering/timestamps are fixed and the native link uses `/Brepro`; toolchain changes can still change artifacts. Workflows pin action commits, Python is selected explicitly, test dependency versions are pinned, upstream files are hash pinned and every build records the source commit and final hashes.

When changing VERSION, update native success/status strings, bootstrap tests, installer version metadata, native `Version.rc`, manifest and both SignPath XML version restrictions. The repository check fails on drift. Update patch windows only after reviewing the exact supported executable; never weaken guards to support an unknown game build.
