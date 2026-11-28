---
id: troubleshooting
title: Troubleshooting
description: Check connection, source and rendering separately.
section: Reference / Help
order: 21
parent: reference
revision: 6cf907086b6f
previous: reference
next: shortcuts
kind: guide
---

Start with the visible symptom. For a report, include the exact message, application build, target, provider state and a short reproduction sequence.

- [Capture stays at zero bytes](doc:troubleshooting#capture-stays-at-zero-bytes)
- [Quest is stuck or no HUD](doc:troubleshooting#quest-is-stuck-or-no-hud)
- [No draw/triangle graph](doc:troubleshooting#no-draw-triangle-graph)
- [One GPU bar or no tiles](doc:troubleshooting#one-gpu-bar-or-no-tiles)
- [Missing Stats/network/memory](doc:troubleshooting#missing-stats-network-memory)
- [Black image or misaligned grid](doc:troubleshooting#black-image-or-misaligned-grid)
- [Antivirus/update failure](doc:troubleshooting#antivirus-update-failure)
- [Native readers do not prepare](doc:troubleshooting#native-reader-preparation)
- [Offline help is blank or loses notes](doc:troubleshooting#offline-help)

## Capture stays at zero bytes {#capture-stays-at-zero-bytes}

**Check.** Confirm the current target/build/IP and plugin port **41855**. Read **Session / Messages** and the target log. A visible game alone does not prove its capture service is responding.

**Remedy.** Stop the failed recording, connect to the intended Editor/development target and retry a short recording. See [Connect](doc:unreal-plugin#connect).

**Expected result.** The plugin reports capabilities, received bytes increase, and Stop finalizes a file.

## Quest is stuck or no HUD {#quest-is-stuck-or-no-hud}

**Check.** Check that the intended scene is visible and the headset is awake. ADB offline, a loading screen and a missing HUD have different causes. Read **Connection** status in CyInsightOVR.

**Remedy.** Start its GPU service if stopped. Resolve the displayed preparation/permission message, select the required HUD destinations and use **Start / Apply HUD**. See [Quest setup](doc:quest-setup).

**Expected result.** The source updates and the selected graph/value appears in the game. Accepted commands alone are insufficient.

## No draw/triangle graph {#no-draw-triangle-graph}

**Check.** Check **HUD graph/value**, rather than Overview alone, the Vulkan APK, the exact Development Vulkan target, layer connection, sample age and publication errors.

**Remedy.** Prepare the supported target and fully close/reopen it after setup or a layer update. Use per-second counters first. See [Draw counters](doc:quest-counters#rate-versus-frame).

**Expected result.** Fresh draw/s or triangles/s samples reach the selected destination. Per-frame values may remain N/A on XR paths without a presentation boundary.

## One GPU bar or no tiles {#one-gpu-bar-or-no-tiles}

**Check.** Identify the recorded source: native scopes, Meta metrics and detailed stages are distinct. Check received event types and whether profiling was prepared before the target GPU context.

**Remedy.** For a new detailed capture, complete [Quest preparation](doc:quest-capture), reopen the game when required and record briefly. An old trace cannot gain absent child scopes.

**Expected result.** The new recording contains the requested stages/tiles with current target and clock information; otherwise retain the coarse result as the available evidence.

## Missing Stats/network/memory {#missing-stats-network-memory}

**Check.** Check the [profile](doc:profiles), compiled instrumentation, received channels, reader and load state. A declared counter can contain no samples.

**Remedy.** Load the required provider once. If the channel was not recorded, enable the supported instrumentation before a new capture. Use [Activities](doc:activities) for the source-specific limits.

**Expected result.** The provider finishes loading and shows actual samples in the chosen interval. Missing data remains unavailable. Full native logs and memory-callstack browsing retain limits.

## Black image or misaligned grid {#black-image-or-misaligned-grid}

**Check.** Inspect saved pixels, foreground target, image/tile observation times and surface dimensions. Sharing consent alone does not prove that game pixels arrived.

**Remedy.** Return to the intended scene, check the image source and make a short [tile/image recording](doc:tile-recording). Adjust the approximate overlay separately from statistics.

**Expected result.** The saved image contains the scene and its time difference is visible. Keep black images flagged; image/tile association does not establish an exact eye, mesh or frame.

## Antivirus/update failure {#antivirus-update-failure}

**Check.** Keep the exact error/detection, path, version and package identity. For managed Windows installs, check engine/UI presence and the signed release error. On Android, check signing-key continuity.

**Remedy.** Use trusted matching Setup or CyInstaller Repair for a damaged managed copy; keep settings backed up. Portable copies use a complete ZIP. Do not disable protection or fabricate receipts. See [Updates](doc:updates).

**Expected result.** The application starts from the intended copy and reopens existing captures. If signature/hash/key checks still fail, retain the error and stop that update.

## Native readers do not prepare {#native-reader-preparation}

**Check.** Check the registered engine root, licensed UE 5.5–5.8 headers/libraries and compatible Visual Studio C++/CMake tools. UE 5.8 needs MSVC 14.44. Read the preparation message.

**Remedy.** Select the correct engine and retry **Prepare native readers** after fixing its prerequisites. Use an available export bridge where appropriate; see [Register Unreal](doc:install-desktop#register-unreal).

**Expected result.** Preparation finishes and native analysis loads actual timing. Keep the original .utrace; its index is only a cache.

## Offline help is blank or loses notes {#offline-help}

**Check.** Check that Documentation.html and the entire DocData directory come from the same export. Local reading preferences depend on the browser’s file-storage policy.

**Remedy.** Restore the complete Documentation folder and open Documentation.html directly, or use Help/F1. Allow local scripts in the chosen browser. Export My space data before clearing storage or changing browsers.

**Expected result.** Both languages, internal links, search and screenshots work without a connection. Local notes remain specific to that browser/profile.


## Quest sources and displays {#quest-architecture}

Complementary components, with separate prerequisites and evidence checks.

```diagram
{
  "type": "flow",
  "title": "Quest sources and displays",
  "nodes": [
    {
      "id": "n0",
      "label": "Unreal: native trace",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "OVR: local service",
      "x": 310,
      "y": 140
    },
    {
      "id": "n2",
      "label": "Optional game layer",
      "x": 0,
      "y": 280
    },
    {
      "id": "n3",
      "label": "Meta GPU sources",
      "x": 0,
      "y": 140
    },
    {
      "id": "n4",
      "label": "HUD / tile overlay",
      "x": 310,
      "y": 280
    },
    {
      "id": "n5",
      "label": "PC recording/analysis",
      "x": 310,
      "y": 0
    }
  ],
  "edges": [
    {
      "to": "n5",
      "from": "n0"
    },
    {
      "to": "n1",
      "from": "n3"
    },
    {
      "to": "n4",
      "from": "n1"
    },
    {
      "to": "n4",
      "from": "n2"
    }
  ],
  "description": "The Unreal trace feeds PC analysis. The local service receives Meta GPU data; the optional game layer supplies extra data for supported displays. These paths have separate prerequisites."
}
```
