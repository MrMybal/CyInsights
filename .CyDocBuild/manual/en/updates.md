---
id: updates
title: Updates, preferences and notices
description: Stable releases, signing continuity and preserved data.
section: Reference / Help
order: 20
parent: reference
revision: ce630a949dd5
previous: glossary
next:
kind: guide
---

Open **Help > Updates** on Windows. The installed or portable copy uses its own CyInstaller engine in `_cyinstall/`. Stable is the default; choose Beta explicitly for prereleases. Automatic checks follow the engine’s schedule and can be disabled.

The update window shows notes and Update/Later/Skip. Opening it keeps CyInsights running. An accepted update requests normal closure, saves capture paths and layout, then relaunches with `--cy-updated-from`. Active capture or analysis prevents closure. Startup/confirm detects unsuccessful starts and offers rollback. Errors remain visible.

## GitHub mode {#github-mode}

This release uses the configured GitHub repository, HTTPS and SHA-256. It has no Ed25519 publisher signature and does not claim Windows Authenticode signing. Online update assets must be accessible without authentication; no GitHub token is included.

## Migrate an existing copy {#migration}

Published releases through Alpha 7 use the former updater: run the trusted new offline Setup in a fresh empty folder. Installed settings stay in LocalAppData/CyInsights. Back up the profile with both copies closed, verify the new copy, then optionally remove the old one. The default managed destination is unchanged; choose another empty folder if it is occupied.

The locally prepared Alpha 8 pins Ed25519. Installations that adopted Ed25519 or root trust refuse an ordinary update back to GitHub mode. Close the application and back up the profile. Uninstall through the old trusted engine while keeping user data, then run the new offline Setup and verify the profile. A second installation with the same app ID is refused even in another folder. Retain the old trusted recovery package. Never replace receipts or silently remove data.

## Portable updates {#portable-updates}

Extract the complete `*-portable.zip`, not the updater’s `*-portable-payload.zip`. The bundled updater manages only this copy, including after moving its complete folder. Preferences, readers, history and logs stay in adjacent **Data/**, preserved during update and rollback. Other copies and installed settings remain separate.

To migrate an older unmanaged ZIP, extract the new archive in a separate folder, then explicitly copy backed-up Data with both copies closed. A damaged managed copy needs a trusted archive/repair; do not invent its engine metadata.

CyInsightOVR retains stable-only Android APK updates with SHA-256, variant, version and certificate checks. Keep the existing APK key. CyInsights/CyInsightOVR use AGPL-3.0-or-later; component notices accompany the distribution. See [Troubleshooting](doc:troubleshooting).
