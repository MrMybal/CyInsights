# CyInstaller packaging for CyInsights (Windows x64)

CyInstaller 0.1.1, official revision `6026757a0f239acae66dffa23233177b0d38a8c7`,
owns installation, release selection, HTTPS download, SHA-256 verification,
replacement, restart and rollback. This distribution explicitly uses
`"signing": {"mode": "github"}`. It has no Ed25519 publisher signature,
private signing key, external verifier or signing workflow. Windows Authenticode
is a separate optional mechanism; these binaries do not claim that signature.

## Prepare and package locally

Download the official `cyinstall-win-x64.zip` and `SHA256SUMS.txt` from the pinned
CyInstaller release. Check the archive against both its published digest and
`.cyinstaller/engine.json` before executing anything. Repository access may be
required to download the build dependency. The runtime never contains credentials.

```powershell
python Tools/prepare_installer.py --archive <download-folder>/cyinstall-win-x64.zip
python Tools/package_release.py --binaries bin/Release --output build/release --version v0.2.2-alpha.10 --cyinstaller build/packaging-tools/CyInstaller/cyinstall.exe
```

For a packaging-only correction, reuse validated executables without recompiling:

```powershell
python Tools/package_release.py --binaries bin/Release-0.2.2-alpha.9 --output build/corrected-release --version v0.2.2-alpha.9 --cyinstaller build/Release-0.2.2-alpha.9/engine/cyinstall.exe --reuse-binaries-from <validated-release>/CyInsights-0.2.2-alpha.9-win-x64.zip
```

The reuse option verifies the three executables against the original payload and its clean provenance. `source_commit` records the compiled source; `packaging_commit` records this packaging revision. Retain the application version when its binaries do not change.

The packager verifies both engine executables before running them. Do not pass
`--key` or generate a key. Use `--previous` only with a compatible CyInstaller
update manifest of the same application and trust policy. Old NSIS manifests and
the locally prepared Ed25519 Alpha 8 are not GitHub-mode predecessors.

Publish every root release asset together: offline Setup EXE, installed payload,
complete Portable ZIP, portable updater payload ZIP, engine archive,
`cyinstaller.json`, `update.json`, SDK/plugin archives and `SHA256SUMS.txt`.
Only the complete Portable ZIP is a first-install user archive. Staging folders,
test fixtures, reports, local Data, keys and PDBs are excluded.

## Identity, data and migration

Permanent identity remains `mrmybal.cyinsights`; distribution remains
`MrMybal/CyInsights`. Installed settings remain `%LOCALAPPDATA%/CyInsights`.
Portable settings/readers/history/logs stay under adjacent `Data/`, declared in
`portable.config`, `data`, `cache`, `logs` and `preserve`. Both modes use only
their own `_cyinstall` engine. Portable receipts are engine-generated, relative
to the copy, and remain usable after moving it. Never synthesize a receipt.

Published releases through Alpha 7 use the former updater. Back up the installed profile in LocalAppData/CyInsights with all copies closed. The default is now LocalAppData/Programs/CyInsights; the parent is unchanged and you can choose another writable, empty folder. If the chosen destination contains a legacy installation, use its verified uninstall procedure first and check that the destination is available. Setup refuses occupied folders before legacy actions. Do not remove unidentified user files or add a suffix to bypass that check.

An existing managed installation in CyInsights-CyInstaller stays in that folder. Changing the default or installing an ordinary update does not move it. To relocate it, close the app, back up its profile outside the installation, record its installer options and Help > Updates preferences, then use its own `_cyinstall/cyinstall.exe uninstall` **without --clean**. Run the corrected Setup, restore those choices and verify the preserved profile and capture paths. Keep the backup until verification. Do not rename the installed folder or edit receipts/registry entries. The Alpha 9 folder-name correction did not advance the application version. Alpha 10 is a newer application release; an ordinary managed update keeps the existing installation path.

The locally prepared Alpha 8 pins Ed25519. Such a copy, and any installation
that has adopted Ed25519/root trust, refuses an ordinary downgrade to GitHub
mode. Keep its trusted recovery package. Close the application, back up the
profile and uninstall through its trusted engine while preserving user data.
Then install the new offline Setup and verify the profile. CyInstaller refuses
a second installed copy with the same app ID, even in a different folder.
Do not bypass the policy or replace its receipts. Free an occupied destination through the verified old uninstall procedure before running Setup.

## Lifecycle and verification

Help > Updates and automatic checks use the local engine. Stable is the default;
Beta includes prereleases. The worker runs startup/confirm and JSONL check;
the native update window handles selection/download/application. Later leaves
the app usable. Accepted updates request normal close, save capture paths and
layout, then relaunch with --cy-updated-from. Active capture/analysis refuses close.
Each portable copy keeps its own state; installed preferences are not overwritten.

Run native adapter/path tests and actual installer/update/portable E2E fixtures.
Verify moved copies, Data preservation, tampered-payload rejection, restart and
rollback. Windows/Quest builds run locally without GitHub Actions. No Linux
application is currently supported. CyInsightOVR retains Android package signing
and its own stable-only APK update flow, using the existing APK key.
