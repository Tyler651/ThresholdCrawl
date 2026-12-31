# Privacy policy

ThresholdCrawl's installer and mod do not collect telemetry, create online accounts, send logs, upload files or check for updates. They do not make network requests. The installer reads Steam library registry/configuration information to locate the selected game and checks running process paths to avoid changing a live installation.

Installation writes the mod's two files, its own `ThresholdCrawlInstallerData` backup/ownership record and its own UE4SS mod-list entry. On a clean installation it can install the documented shared UE4SS files. It preserves existing compatible shared settings and companion mods. Runtime diagnostic logs/status files remain in the mod's local Scripts directory. There is no automatic log upload.

UE4SS is an upstream, MIT-licensed mod loader distributed with its original files and license. It runs in the game process, supports other mods and can produce its own local logs/dumps according to its configuration. Review its [source and documentation](https://github.com/UE4SS-RE/RE-UE4SS) and the behavior of any other mods you install. This policy cannot describe telemetry or network behavior of unrelated mods, Steam or the game.

Development builds fetch dependencies from GitHub and Python package infrastructure. If signing is approved, GitHub Actions and SignPath receive build artifacts and source/build provenance as part of release production. Those services have their own privacy policies. End-user installation does not automatically send anything to those services; Windows antivirus and certificate validation may independently contact their providers.

Information you voluntarily put in GitHub issues, release discussions or SignPath application forms is processed by those services. Inspect clips/logs before sharing them. Contact the maintainer through the repository for privacy questions.
