# Code signing policy

## Current status

**Unsigned; SignPath Foundation application preparation only.** No production signing certificate/subscription has been granted. Do not describe the project as SignPath-sponsored before approval. No workflow manufactures a local/self-signed trust root or disables Windows protections.

The following sponsorship statement is reserved for use after approval, not a statement of present support: “Free code signing provided by SignPath.io, certificate by SignPath Foundation”. At activation, update this page, the README and release-page signing policy together.

## Roles and source control

- Maintainer/trusted author: [@Tyler651](https://github.com/Tyler651).
- Reviewer of external changes: @Tyler651.
- Release/signing approver: @Tyler651, using manual approval in the signing service.

This is currently a solo-maintainer project; it does not claim independent review of the maintainer's own changes. Add a second named trusted reviewer if independent review is required. All repository/signing participants must enable MFA. External contributions require maintainer review. CODEOWNERS identifies the current responsible maintainer.

## Proposed release process after approval

Only source built from the protected main branch of `Tyler651/ThresholdCrawl` on GitHub-hosted runners can request production signatures. Ordinary PR/CI builds receive no signing secret. Manual dispatch, the release-signing environment and SignPath production-policy approval gate release requests. Protect main/tags against force pushes/deletion and require CI/review as appropriate for the actual team.

1. Build/test the native DLL with consistent product/version metadata.
2. Upload the exact native artifact to GitHub Actions and request SignPath approval using `signpath/native.xml`.
3. Verify a trusted timestamped signature from the configured exact publisher subject. Confirm code/resources match the unsigned build apart from Authenticode fields.
4. Embed that exact signed DLL with pinned, unchanged upstream UE4SS files; build/test the installer and verify its embedded resource.
5. Request a separate approved installer signature using `signpath/installer.xml`, then perform the same publisher/image checks and regenerate hashes for final artifacts.
6. Publish a reviewed release explicitly labeled with its actual signature status and source commit. The workflow produces artifacts for maintainer publication; it does not automatically publish releases.

Only our own native DLL and installer are submitted for signing. Upstream DLLs are not signed under this project identity. Signing-service eligibility, certificate availability and required policies remain subject to Foundation review.

Privacy: the mod/installer do not transfer information to other networked systems. Development/signing and game/upstream-loader behavior are detailed in [PRIVACY.md](../PRIVACY.md).
