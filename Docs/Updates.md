# Application updates

Windows installed and portable updates are delegated to the local **CyInstaller
0.1.0**, revision `410d520`. Open **Help > Updates** to check, configure automatic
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

Published versions through Alpha 7 used the former updater. Migrate using a
trusted new offline Setup in an empty folder. Installed configuration stays in
`%LOCALAPPDATA%/CyInsights`. Back it up with both apps closed before switching.
The default destination remains Programs/CyInsights-CyInstaller; choose another
empty folder if occupied. Old NSIS files are not automatically removed.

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
