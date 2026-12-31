# Installation, testing and removal

Close the selected game copy before changing the mod. Run the release EXE, select the game root and use Install / Update or Remove mod. Normal Steam launch is unchanged. Do not hot reload native patches.

ThresholdCrawl owns only its bootstrap/helper, its mod-list line and its own `ThresholdCrawlInstallerData` records/backups. Compatible UE4SS runtime/settings are reused; a clean installation can add the five pinned upstream files. Updates retain the removal baseline. Removal disables the mod and removes/restores only unchanged owned files. Edited files are retained and reported. Shared loader files remain when other mods need them.

The installer refuses unknown executable hashes, a different loader/runtime, linked/path-traversal locations and a selected running game. It does not stop games. It preserves ThresholdCap, ThresholdLookDown and their installer records. Keep matching crawl versions on host and clients.

For a quick test, crawl and sweep mouse direction through a circle, look fully down and check for one arm pair, then stand and use a held item. Have a friend check that your full body remains visible. Test real low-clearance holes, host/client correction, death/respawn and map travel. Stock observer animations remain directional; no replacement 360-degree animation assets are included.

The native log should contain `SUCCESS: ThresholdCrawl v0.3.1 patches verified and applied.` Status includes `PatchesApplied`, `SteadyViewUpdates`, `OwnerViewChecks`, `OwnerViewFallbacks` and `HiddenOwnerMeshes`. Zero hidden layers while standing may be normal. Logs are local to the mod's Scripts directory; review them before attaching to an issue.
