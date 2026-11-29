---
id: install-desktop
title: Install and prepare native readers
description: Windows installer, portable archive and explicit engine registration.
section: Guides
order: 1
parent: desktop
revision: 8fa39feef289
previous: desktop
next: opening-traces
kind: guide
---

The desktop product targets Windows x64; Android recordings are analyzed on the PC. Both Windows formats include the application, helper tools, this complete offline manual and license notices.

## Choose an edition {#choose-edition}

Use the trusted offline Setup EXE for a managed per-user installation with CyInstaller. The destination remains editable; choose any empty folder you can write to. The default is `%LOCALAPPDATA%/Programs/CyInsights`. Close CyInsights and capture tools first. Keep the packaged `cyinstall.exe` and `cyinstall-ui.exe` with the application. See [Updates](doc:updates) for stable/Beta selection, repair and migration from the former installer.

For the Portable ZIP, extract the complete archive into a writable folder and run `CyInsightsApp.exe`. Keep all packaged helper tools, `Documentation/`, license notices and `cyinsights-portable.txt`. The complete CyInstaller Portable ZIP includes its local updater. Use **Help > Updates** after extraction or moving the complete folder; `Data/` is preserved. See [migration](doc:updates#migration) for older copies and trust policies.

## Portable data {#portable-data}

With cyinsights-portable.txt present, preferences, window layout, native-reader cache and logs use the adjacent Data/ folder. Move the complete folder to keep those files. This edition does not read the installed edition's preferences. Registered Unreal paths/readers remain tied to the host engine installation; the browser and operating system can still keep their own temporary data and reading preferences. Original recordings remain separate from settings/index caches.

## Register Unreal {#register-unreal}
In Session, expand Sources / Native analyzer. Use **Browse engine folder** to select the engine root or its `Engine` directory, or enter the path and choose **Add engine**. Registration is saved and preparation starts automatically in the background. **Prepare native readers** retries preparation for the selected installation. It builds the matching adapters, not the entire engine. A licensed compatible UE 5.5–5.8 installation, its headers/libraries and a compatible C++ toolchain are required; UE 5.8 needs MSVC 14.44.

Expected result: the selected engine and preparation status appear in Session. When ready, open a trace or retry **Analysis > Analyze native timing**. If preparation fails, keep its exact message and check [native-reader troubleshooting](doc:troubleshooting#native-reader-preparation).

Engines are added explicitly, without an automatic disk-wide search. If a reader is missing/incompatible, register the correct engine and retry Analysis > Analyze native timing after preparation finishes. An export bridge remains available for supported providers. Engine binaries from Epic are not redistributed in this package.

Reader version support and plugin compatibility are different questions. An incomplete local SDK can block preparation even when the plugin supports that engine family. Preserve the original .utrace; a persistent index is a cache, not the recording. An antivirus may remove a successfully compiled executable, so verify the exact installed file/report if launch fails.

Next: [Unreal plugin](doc:unreal-plugin) or [Open a recording](doc:opening-traces).
