# Security

Current supported mod version: 0.3.1 on the exact supported game build documented in README.md. Report installer path handling, ownership/rollback problems, unexpected network/file activity or release-integrity concerns to the maintainer. If GitHub private vulnerability reporting is enabled, use it from the repository Security page. Otherwise open a minimal issue asking for a private reporting route; do not post exploit details, tokens or private files publicly.

Runtime patching is intentional game-mod behavior: UE4SS loads our helper in the game process, which checks the full executable hash and original bytes before applying nine scoped movement/view changes. It is not a security product and does not bypass antivirus, anti-cheat or certificate checks. No remote process injection tool is provided by this project. Unsupported game builds are rejected.

An antivirus detection should be investigated using the exact detection name and file hash. Submit suspected false positives to the detecting vendor. Do not disable endpoint protection, conceal the payload, or claim that a signature proves the code is harmless. Release signing, if approved, establishes origin and integrity and remains separate from antivirus classification.
