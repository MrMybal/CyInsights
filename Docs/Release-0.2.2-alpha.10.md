# CyInsights 0.2.2 Alpha 10

**Windows x64 and Quest arm64 · ALPHA**

## CyInsightLib recordings

- Open `.cytrace` files directly from File > Open capture, without an Unreal analyzer.
- Import CPU scopes, caller-provided GPU zones, frames and exact numeric counters into the native analysis views.
- Inspect marks, thread names, severity/category logs and versioned custom payloads in **Trace journal**.
- Retain unknown custom data, declared losses and incomplete-capture diagnostics.
- Consume the separately maintained MIT [CyInsightLib](https://github.com/MrMybal/CyInsightLib) reader; the application remains AGPL.

## Installation and updates

The rebuilt Windows Setup, portable edition and updater payloads carry version
0.2.2-alpha.10. Managed Alpha 9 installations can update through **Help > Updates**
with **Beta** selected; Stable continues to exclude prereleases. Profiles, portable
Data, custom installation paths and update preferences are preserved.
The optional file-association setting now includes `.cytrace`.

CyInstaller 0.1.1 is the same engine already distributed with the corrected
Alpha 9 packages; source pins now match that published engine. Trust remains
GitHub HTTPS/SHA-256 mode. Windows Authenticode signing is not claimed.

The CyDoc **0.2.0** manual includes complete English/French `.cytrace` instructions.
Standard and experimental Vulkan Quest APKs use Android version code **8** with
the existing signing certificate. No new Quest profiling feature is introduced.

## Limits and migration

Unreal `.utrace` still requires the installed licensed analyzer/native readers.
GPU timings in `.cytrace` are supplied by the recording application; this release
does not add a graphics-query SDK. Unaligned GPU times remain identified as such.
The `.cytrace` journal does not imply full Unreal log/memory provider support.
No Linux/macOS desktop package is provided. Quest device behavior remains subject
to device validation. Old Ed25519/root-trusted or unmanaged copies keep their
[documented migration procedure](Updates.md).

[Downloads](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.10) ·
[Issues](https://github.com/MrMybal/CyInsights/issues)
