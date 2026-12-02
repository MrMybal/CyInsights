# Application updates

Windows installed and portable updates are delegated to the local **CyInstaller
0.1.1**, revision `6026757`. Open **Help > Updates** to check, configure automatic
checks or select a channel. Stable is the default; Beta explicitly includes
prereleases. Every copy uses its own `_cyinstall/` engine.

## Install, update, restart

Use the complete offline Setup EXE for installation, or the complete
`*-win-x64-portable.zip` for portable use. `*-portable-payload.zip` is for the
updater and cannot replace that user archive. CyInstaller creates its receipts.
The native window supports Update/Later/Skip. Opening it leaves CyInsights
running; accepted updates request normal closure and save capture paths/layout.
An active capture or analysis prevents closure. Relaunch restores existing
capture paths and consumes `--cy-updated-from`; startup/confirm supports rollback
after unsuccessful initialization. Network/integrity errors remain visible.

## GitHub mode and migration

The manifest explicitly selects `signing.mode: github`: the configured repository,
HTTPS and SHA-256 provide distribution and integrity checks. No Ed25519 publisher
signature, key, external signature verifier or signing workflow is used. This
does not claim Windows Authenticode signing. Online assets must remain readable
without authentication; no GitHub token is included in the application.

Published releases through Alpha 7 use the former updater. Back up the installed profile in LocalAppData/CyInsights with all copies closed. The default is now LocalAppData/Programs/CyInsights; the parent is unchanged and you can choose another writable, empty folder. If the chosen destination contains a legacy installation, use its verified uninstall procedure first and check that the destination is available. Setup refuses occupied folders before legacy actions. Do not remove unidentified user files or add a suffix to bypass that check.

An existing managed installation in CyInsights-CyInstaller stays in that folder. Changing the default or installing an ordinary update does not move it. To relocate it, close the app, back up its profile outside the installation, record its installer options and Help > Updates preferences, then use its own `_cyinstall/cyinstall.exe uninstall` **without --clean**. Run the corrected Setup, restore those choices and verify the preserved profile and capture paths. Keep the backup until verification. Do not rename the installed folder or edit receipts/registry entries. The Alpha 9 folder-name correction did not advance the application version. Alpha 10 is a newer application release; an ordinary managed update keeps the existing installation path.

The locally prepared Alpha 8 adopted Ed25519. An Ed25519/root-trusted installation
rejects a normal update to GitHub mode. Close it and back up the profile, then
uninstall it through its trusted engine without deleting user data. The same
application ID cannot be installed twice, even in different folders. Run the new
offline Setup, verify the preserved profile and keep the old trusted recovery package.
Do not weaken its policy, invent receipts or silently erase data.

## Portable copies

Data stays in adjacent `Data/`, including preferences, native-reader cache,
history and logs. The engine-generated portable receipt uses `install_dir: .`
and relative paths; it is resolved against the executable's root, never cwd.
Move the complete folder. The local updater changes only this copy and preserves
Data during update and rollback. Other portable copies and installed settings
remain separate. Older unmanaged ZIPs migrate by extracting the complete new
ZIP separately and explicitly copying backed-up Data with both copies closed.

## Quest

CyInsightOVR keeps Android updates, Standard/Vulkan identity, increasing version
code, SHA-256 and certificate continuity. Use the existing APK key; do not
uninstall with data loss as a normal update. Windows CyInstaller does not install
Android applications. No Linux application package is available.

## Publishing

See [local packaging](../Tools/CyInstaller/README.md). Publish the coherent set of
Setup, installed/portable payloads, complete portable archive, engine, manifests,
SDK/plugin archives, Quest APKs and SHA256SUMS. Generation and testing are local.
