# ThresholdCrawl v0.3.1 — unsigned initial public test release

Retains continuous input-driven crawl steering, the stable prone camera, quicker transitions and the existing speed. Corrects the v0.3 visibility check that could leave duplicate arm layers visible. It now uses the supported game's guarded visibility getter.

The maintainer reports the v0.3.1 arm fix works in local gameplay. Wider multiplayer, progression, respawn/travel and held-item coverage remains incomplete. Automated fixtures do not establish game behavior.

This repository build adds consistent native version metadata, portable build scripts and game-free CI; runtime movement/view source remains the v0.3.1 implementation. The optional positive proprietary-file hash test requires a local authorized game file and is explicitly skipped in public CI. The shipping hash guard remains mandatory.

Close the game before Install / Update or Remove mod. The installer updates the existing ThresholdCrawl folder and preserves companion mods/settings. Host and clients should use matching versions.

**Unsigned:** no SignPath certificate or sponsorship is active. Windows/antivirus may block it. See the repository's [Code signing policy](https://github.com/Tyler651/ThresholdCrawl/blob/main/docs/CODE_SIGNING_POLICY.md) and verify SHA256SUMS against the release assets. A checksum does not establish publisher trust. Report the exact detection name rather than disabling antivirus.

Assets: standalone setup EXE, mod-only ZIP (requires the supported shared loader), native DLL, build manifest and SHA256SUMS. Build/source information is in the repository; no game assets or executable are included.
