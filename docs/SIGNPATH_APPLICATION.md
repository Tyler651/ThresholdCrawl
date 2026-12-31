# SignPath Foundation application draft — not submitted

Apply through https://signpath.org/apply after the public repository, initial release and hosted CI run are available. Read https://signpath.org/terms. The Foundation requires verifiable reputation and may decline a new project; do not invent adoption, reviews or sponsorship. This is an application, not a guarantee of acceptance.

## Project fields

- Name: ThresholdCrawl
- Maintainer: GitHub user Tyler651. Enter your own verified contact email directly in the application; it is deliberately not stored in this repository.
- Repository/homepage: https://github.com/Tyler651/ThresholdCrawl
- Releases: https://github.com/Tyler651/ThresholdCrawl/releases
- License: MIT
- Language/platform: C++ x64 native DLL, Lua bootstrap, C# Windows Forms installer, Python/PowerShell build tooling; Windows.
- Signing artifacts: ThresholdCrawlNative.dll and ThresholdCrawl-Setup.exe, product name ThresholdCrawl, current product version 0.3.1.0.
- Policies: docs/CODE_SIGNING_POLICY.md, PRIVACY.md, SECURITY.md and CONTRIBUTING.md.
- Build provenance: .github/workflows/ci.yml and .github/workflows/release-signed.yml. Signing remains disabled pending approval.

## Suggested description

ThresholdCrawl is a free community mod for The Backrooms: Threshold. It retains the game's prone state while improving continuous steering, crawl transition timing, local camera stability and duplicate first-person limb presentation. Its standalone installer can install/update/remove the mod independently of companion mods and preserves compatible shared UE4SS settings.

The project distributes no proprietary game binaries or assets. It includes a documented MIT-licensed UE4SS dependency, retrieved from the official release and pinned by archive and individual file hashes. We request signatures only for our own source-built helper and installer, not the upstream loader DLLs.

The loader runs in the game process; the helper intentionally performs nine runtime movement/view patches after validating the exact full game-executable SHA-256 and twenty engine-layout/call windows. This game-mod behavior may trigger antivirus heuristics and is disclosed for your eligibility review. We do not disable security tools, obfuscate the payload or provide anti-cheat/security bypass functionality.

The public build runs native synthetic call-site/visibility regressions, Lua bootstrap tests, installer transactional/path/ownership/process regressions and form layout checks on GitHub-hosted Windows runners. It does not need a copy of the game and does not claim fixture tests prove multiplayer/gameplay correctness. Proposed signing uses two manual approvals: sign the helper, embed it, then sign the final installer and verify exact contents.

This is a new, solo-maintainer project with early maintainer/friend gameplay testing. We have no established public adoption statistics or independent security audit to claim. Please advise whether the project currently meets your reputation and software-eligibility requirements, including its disclosed mod-loader/runtime-patching behavior, or what evidence is needed before reconsideration.

## Evidence to fill in after publication

- First successful hosted CI run: add the actual Actions run URL.
- Initial public release: add its actual tag/release URL and final SHA256SUMS.
- Public user reports: link only voluntarily published reports; do not publish private conversations or recordings without consent.
- MFA: confirm actually enabled on GitHub and SignPath before claiming it.
- SignPath/GitHub app permissions: confirm the approved repository only.
- Named reviewer/approver: Tyler651; disclose solo role accurately.

## Scope of this draft

No application has been sent, no terms have been accepted on the user's behalf and no signing access has been granted. The account owner must review the application and complete provider/account requirements. Keep signing tokens out of the repository and application text.
