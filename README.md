# ThresholdCrawl

A community crawl-movement mod for **The Backrooms: Threshold** on Windows x64. It keeps the game's prone mechanic while improving steering, transition timing and camera comfort.

- Continuous input-driven crawl steering with an uninterrupted local crawl cycle.
- A steady prone camera that retains mouse pitch/yaw and the game's eye-wall trace.
- Local duplicate-hand suppression, with restoration when leaving crawl.
- Faster entry/exit and the existing 72/52 speed multiplier.
- A standalone install/update/remove EXE with independent ownership records.

Current version: **0.3.1**. Supported Steam build: **27748096**. The executable must match SHA-256 `B47E28BEFA3D7D86973930F2F119925EE8D0697246F28360C970A9772EF4AE20`. Unsupported builds are refused before runtime patching. UE4SS version: **4.0.0**.

This is an independent mod, not an official game release. No game executable, content assets, saves or Steam account files are distributed here. The maintainer's early playtest reports say v0.3.1 improved movement and resolved duplicate hands. Broad multiplayer/progression coverage remains incomplete; host and clients should use matching versions. Other players still see the game's stock directional crawl clips with crossfades.

## Install or update

Download `ThresholdCrawl-Setup.exe` from [Releases](https://github.com/Tyler651/ThresholdCrawl/releases). Close the selected game copy, run the EXE, choose the game folder and click **Install / Update**. Updating replaces the older ThresholdCrawl payload in its existing mod folder. Restart normally through Steam.

The installer requests administrator permission. It preserves shared UE4SS settings, ThresholdCap, ThresholdLookDown and their separate installer records. Edited mod files are reported rather than silently overwritten. To remove, close the game, run the installer, choose **Remove mod** and restart. Do not hot reload. See [installation details](docs/INSTALL.md).

## Build and verify

See [BUILD.md](BUILD.md). The repository includes native call-site fixtures, Lua bootstrap tests and installer regression/layout tests. CI builds on GitHub-hosted Windows runners without the proprietary game. An optional local game-file hash check is documented separately. CI success does not establish gameplay correctness.

The build downloads five explicitly whitelisted files from the official, SHA-256-pinned UE4SS release. Upstream code is MIT licensed; it is not re-signed as our work. See [third-party notices](THIRD_PARTY_NOTICES.md).

## Code signing policy

**Current status: unsigned. Free SignPath Foundation signing has not been approved or activated.** This repository contains the application materials and a disabled signing workflow. No Foundation sponsorship is claimed.

See [Code signing policy](docs/CODE_SIGNING_POLICY.md) for roles, approval requirements and the proposed two-stage signing process. Signed releases, if approved, will be identified explicitly; build hashes alone are not proof of publisher identity. Signing does not guarantee antivirus acceptance.

## Privacy and support

The mod and installer contain no telemetry, account login, advertising or automatic update network requests. Builds fetch public dependencies; game/Steam multiplayer networking remains the game's responsibility. Read the [privacy policy](PRIVACY.md).

Report gameplay issues through [GitHub Issues](https://github.com/Tyler651/ThresholdCrawl/issues). Include mod/game versions and whether you were host or client. Review logs before uploading them; do not include saves, credentials or private account data. See [SECURITY.md](SECURITY.md) for security reports.

Maintainer: [@Tyler651](https://github.com/Tyler651). Source license: [MIT](LICENSE).
