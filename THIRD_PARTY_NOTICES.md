# Third-party notices

The root MIT license applies to ThresholdCrawl's own source, build scripts and documentation. It does not replace upstream licenses or confer rights to the game.

## UE4SS 4.0.0

- Upstream source: https://github.com/UE4SS-RE/RE-UE4SS
- Release/source tag: https://github.com/UE4SS-RE/RE-UE4SS/releases/tag/v4.0.0
- License: MIT, Copyright (c) 2022 Narknon. Full upstream license: [licenses/UE4SS-MIT.txt](licenses/UE4SS-MIT.txt).
- Pinned archive and exact redistributed files/hashes: [dependencies/ue4ss.json](dependencies/ue4ss.json).

The installer contains unchanged upstream `dwmapi.dll`, `ue4ss/UE4SS.dll`, `UE4SS-settings.ini`, the SDK backend JSON and LICENSE. The build downloads the official archive, checks its published SHA-256 and all five file hashes, then copies only those files. ThresholdCrawl does not claim authorship of UE4SS and its proposed signing subscription must not sign upstream DLLs as ThresholdCrawl code. Upstream files may remain unsigned within our signed installer, subject to provider review.

## Development dependencies

Lua bootstrap fixtures use Lupa 2.9 (`lupa.lua54`), an MIT-licensed Python/Lua binding: https://github.com/scoder/lupa. It is installed for tests and is not bundled with the mod or installer. Python, Visual Studio, the Windows SDK and .NET Framework are build/system tooling and are not redistributed here.

GitHub Actions workflows reference pinned upstream actions; each action retains its own upstream license. Action revisions are recorded directly in the workflow. Dependency updates require review.

No proprietary game files, Unreal asset packages, game recordings, user saves, Steam libraries or companion-mod binaries are part of this source repository or its release payload.
