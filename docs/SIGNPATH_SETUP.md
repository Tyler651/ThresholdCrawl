# Activate signing after approval

The workflow is prepared but disabled. Foundation approval and actual signing configuration are outstanding. Official references: [terms](https://signpath.org/terms), [application](https://signpath.org/apply), [GitHub connector](https://docs.signpath.io/trusted-build-systems/github), [artifact syntax](https://docs.signpath.io/artifact-configuration/syntax).

## Before applying

1. Publish this source repository and an explicitly unsigned initial release. Complete a hosted CI build and record its run URL.
2. Enable GitHub MFA. Configure branch/tag protections, CI requirements and real review/approver responsibilities appropriate to the team. Enable private vulnerability reporting if desired.
3. Review the application draft and submit it through the Foundation's form. Be candid about the project's age, early user testing, bundled UE4SS loader and runtime patching. Acceptance is discretionary; there is no instant free public-trust certificate here.

## After acceptance

Enable MFA for SignPath users. Link the approved GitHub repository to SignPath's GitHub.com trusted build system and install the SignPath GitHub app for this repository only, following the provider's requested permissions. Configure production certificate/policy and manual approval roles as the Foundation directs. Do not grant signing access to unrelated repositories.

Create artifact configurations with slugs `native` and `installer` using the two XML files in `signpath/`. Their roots are ZIPs because GitHub upload-artifact packages each exact file into a ZIP. They constrain product name/version and sign only our own matching file. Upstream UE4SS DLLs must not be included in the native signing request.

Create a GitHub Actions environment named `release-signing` restricted to main, with a required maintainer reviewer if the account/repository plan supports it. Set its signing token secret as `SIGNPATH_API_TOKEN`, with only submitter access to this project's approved policy. Never paste the token into issues, commits, application drafts or chat.

Set these as repository-level Actions variables (the enable flag is evaluated before the environment is loaded):

| Variable | Meaning |
| --- | --- |
| SIGNPATH_ORGANIZATION_ID | Your approved SignPath organization ID |
| SIGNPATH_PROJECT_SLUG | The approved project slug |
| SIGNPATH_SIGNING_POLICY_SLUG | The production policy requiring manual approval |
| SIGNPATH_EXPECTED_SUBJECT | Exact full subject of the approved publisher certificate; used for validation |
| SIGNPATH_ENABLED | Set to `true` only after configuration and policy review |

Dispatch “Sign release after Foundation approval” from main. Approve each request in SignPath after reviewing its source commit and artifact. The workflow verifies the returned helper before embedding it and verifies the final returned installer before producing the signed release artifact. It refuses missing/untrusted/mismatched publishers, missing timestamps, altered code/resources and changed embedded payloads.

Inspect the signed workflow artifact, source commit, signatures and hashes, then publish it in a GitHub release. Update the README/signing policy/release-page attribution only after actual approval and a successful production signature. Do not publish test-certificate outputs as publicly trusted releases. No workflow currently creates releases automatically.

## Review limitations

The XML has been checked locally for well-formedness and matching metadata, but only SignPath can validate it against your configured service/schema/policies. End-to-end signing requires approval and cannot be tested without that access. A valid signature does not guarantee antivirus clearance; investigate and submit actual false-positive detections separately.
