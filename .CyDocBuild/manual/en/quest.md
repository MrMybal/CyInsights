---
id: quest
title: CyInsightOVR on Quest
description: Configure the standalone app, statistics HUD and optional heatmap.
section: Guides
order: 30
revision: b40b5127b178
previous: welcome
next: quest-setup
kind: guide
---

[Set up the application](doc:quest-setup), then choose [graphs and numerical values](doc:quest-hud). The [draw/triangle guide](doc:quest-counters) explains rates and missing frame boundaries. The separate [heatmap overlay](doc:quest-heatmap) helps locate costly surface regions; [record tiles and images](doc:tile-recording) to examine them later on Windows.


## Choose the required setup {#choose-setup}

| Goal | Requirements | Expected result |
| --- | --- | --- |
| Ordinary system statistics | Standard or Vulkan APK; open the app to start its service | Fresh available metrics in Overview |
| In-game statistics | One-time Meta HUD authorization and selected HUD destinations | Selected graph/value visible in the game |
| Extra draw/triangle metrics | Vulkan APK, supported Development Vulkan target, prepared layer and target reopen | Fresh per-second counters; frame variants can remain N/A in XR |
| Tile overlay | Compatible detailed Meta data and prepared target | Sampled costs in the separate overlay; alignment is approximate |
| Later PC analysis | Finalized recording with the requested sources | Available data loads in CyInsights on Windows |

Start with [setup](doc:quest-setup), then [a first HUD](doc:quest-hud#first-hud). Detailed game overlays have more requirements than ordinary system statistics.
