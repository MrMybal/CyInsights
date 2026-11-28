---
id: quest-hud
title: Choose HUD graphs and text
description: Independent destinations, live apply and nine positions.
section: Guides
order: 14
parent: quest
revision: eb844af0761f
previous: quest-setup
next: quest-counters
kind: guide
---

Open Display & HUD > Graphs & HUD.


## Show a first HUD {#first-hud}

Goal: display one available metric in the game. Complete [Quest setup](doc:quest-setup), including HUD authorization. Begin with an ordinary available system metric; custom draw/triangle metrics require the Vulkan target setup.

```steps
{
  "items": [
    {
      "title": "Choose one metric",
      "body": "Open **Display & HUD > Graphs & HUD**. Find a row with fresh values.",
      "result": "The metric has a known unit and updates in Overview.",
      "troubleshooting": "If the source is missing or stale, inspect **Connection** before selecting a display."
    },
    {
      "title": "Choose its destination",
      "body": "Select **HUD graph**, **HUD value**, or both. Overview alone is for the configuration app.",
      "result": "The chosen row requests the intended in-game destination.",
      "troubleshooting": "Use the destination table below to check the selection."
    },
    {
      "title": "Apply and check the game",
      "body": "Choose **Start HUD** or **Apply HUD**, return to the intended scene and keep the headset awake.",
      "result": "The selected curve/value is visible and updates. Configuration remains available.",
      "troubleshooting": "Follow [No HUD](doc:troubleshooting#quest-is-stuck-or-no-hud) or [No draw graph](doc:troubleshooting#no-draw-triangle-graph) for the actual symptom."
    }
  ]
}
```

| Column | Destination |
| --- | --- |
| HUD graph | In-game curve |
| HUD value | In-game numerical text |
| Overview | Configuration-app curve only |

Choose graph only, value only or both. Add draw calls + triangles adds both for the primary rate counters without clearing other choices; it does not select only per-presented-frame variants. All HUD graphs selects listed curves; Clear HUD clears selections. Search and GPU/CPU/Memory/Device filters reduce the table.

Start HUD applies choices and leaves configuration open. Running checkbox changes are saved/applied after a short debounce; Apply HUD retries explicitly. Stop HUD is separate from the heatmap. Nine placements include Top center, Center and Bottom center. Shared statistics size/position and tile-overlay opacity/position are independent.

Native Meta values use its installed HUD. Extra raw GPU/geometry metrics use the public custom-metric route through the selected Development game's Vulkan layer: Meta scopes those metrics to the actual VR application. Use the Vulkan APK, exact target and one complete target reopen after preparation/update. If a custom graph is absent, inspect the target layer connection and the publication error shown in the app; accepting the settings alone does not mean the game is publishing values.

[N/A] means absent/stale/unusable, not zero. [partial] means incomplete known totals. See [Counters](doc:quest-counters) and [Troubleshooting](doc:troubleshooting).


## Choose each destination {#hud-selection}

Graph/text flags are independent. Overview alone never requests an in-game graph.

```diagram
{
  "type": "flow",
  "title": "Choose each destination",
  "nodes": [
    {
      "id": "n0",
      "label": "Find metric row",
      "x": 310,
      "y": 0
    },
    {
      "id": "n1",
      "label": "HUD graph: curve",
      "x": 0,
      "y": 140
    },
    {
      "id": "n2",
      "label": "HUD value: text",
      "x": 310,
      "y": 140
    },
    {
      "id": "n3",
      "label": "Overview: app only",
      "x": 620,
      "y": 140
    },
    {
      "id": "n4",
      "label": "Start / Apply HUD",
      "x": 310,
      "y": 300
    },
    {
      "id": "n5",
      "label": "Check source/display",
      "x": 310,
      "y": 430
    }
  ],
  "edges": [
    {
      "to": "n1",
      "from": "n0"
    },
    {
      "to": "n2",
      "from": "n0"
    },
    {
      "to": "n3",
      "from": "n0"
    },
    {
      "to": "n4",
      "from": "n1"
    },
    {
      "to": "n4",
      "from": "n2"
    },
    {
      "to": "n5",
      "from": "n3"
    },
    {
      "to": "n5",
      "from": "n4"
    }
  ],
  "description": "Graph, value and Overview are independent choices. Start / Apply HUD applies the in-game choices; Overview displays only in the configuration app."
}
```
