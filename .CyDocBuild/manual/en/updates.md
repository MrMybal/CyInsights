---
id: updates
title: Updates, preferences and notices
description: Stable releases, signing continuity and preserved data.
section: Reference / Help
order: 20
parent: reference
revision: 5e556a4bb34f
previous: glossary
next:
kind: guide
---

Open **Help > Updates** on Windows. The installed or portable copy uses its own CyInstaller engine in `_cyinstall/`. Stable is the default; choose Beta explicitly for prereleases. Automatic checks follow the engine’s schedule and can be disabled.

The update window shows notes and Update/Later/Skip. Opening it keeps CyInsights running. An accepted update requests normal closure, saves capture paths and layout, then relaunches with `--cy-updated-from`. Active capture or analysis prevents closure. Startup/confirm detects unsuccessful starts and offers rollback. Errors remain visible.

## GitHub mode {#github-mode}

This release uses the configured GitHub repository, HTTPS and SHA-256. It has no Ed25519 publisher signature and does not claim Windows Authenticode signing. Online update assets must be accessible without authentication; no GitHub token is included.

## Migrate an existing copy {#migration}

Published releases through Alpha 7 use the former updater. Back up the installed profile in LocalAppData/CyInsights with all copies closed. The default is now LocalAppData/Programs/CyInsights; the parent is unchanged and you can choose another writable, empty folder. If the chosen destination contains a legacy installation, use its verified uninstall procedure first and check that the destination is available. Setup refuses occupied folders before legacy actions. Do not remove unidentified user files or add a suffix to bypass that check.

An existing managed installation in CyInsights-CyInstaller stays in that folder. Changing the default or installing an ordinary update does not move it. To relocate it, close the app, back up its profile outside the installation, record its installer options and Help > Updates preferences, then use its own `_cyinstall/cyinstall.exe uninstall` **without --clean**. Run the corrected Setup, restore those choices and verify the preserved profile and capture paths. Keep the backup until verification. Do not rename the installed folder or edit receipts/registry entries. The Alpha 9 folder-name correction did not advance the application version. Alpha 10 is a newer application release; an ordinary managed update keeps the existing installation path.

The locally prepared Alpha 8 pins Ed25519. Installations that adopted Ed25519 or root trust refuse an ordinary update back to GitHub mode. Close the application and back up the profile. Uninstall through the old trusted engine while keeping user data, then run the new offline Setup and verify the profile. A second installation with the same app ID is refused even in another folder. Retain the old trusted recovery package. Never replace receipts or silently remove data.

## Portable updates {#portable-updates}

Extract the complete `*-portable.zip`, not the updater’s `*-portable-payload.zip`. The bundled updater manages only this copy, including after moving its complete folder. Preferences, readers, history and logs stay in adjacent **Data/**, preserved during update and rollback. Other copies and installed settings remain separate.

To migrate an older unmanaged ZIP, extract the new archive in a separate folder, then explicitly copy backed-up Data with both copies closed. A damaged managed copy needs a trusted archive/repair; do not invent its engine metadata.

CyInsightOVR retains stable-only Android APK updates with SHA-256, variant, version and certificate checks. Keep the existing APK key. CyInsights/CyInsightOVR use AGPL-3.0-or-later; component notices accompany the distribution. See [Troubleshooting](doc:troubleshooting).
