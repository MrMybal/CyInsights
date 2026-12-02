---
id: welcome
title: Start here
description: Choose a workflow and use this offline guide.
section: Guides
order: 0
revision: e8bd2e40dee7
previous:
next: desktop
kind: guide
---

CyInsights helps you find where a recorded application or Unreal frame spends its time. Use the Windows application for CPU/GPU timelines, counters, tasks and activities. CyInsightOVR provides Quest statistics and optional development overlays. The Unreal plugin records the game data.

## Choose your workflow {#choose-your-workflow}

| You want to… | Start with | Continue with |
| --- | --- | --- |
| Analyze your first recording | [First investigation](doc:desktop#first-investigation) | [Timeline](doc:timeline) → [Frames](doc:frames) → [Functions](doc:functions) |
| Record gameplay | [First recording](doc:capture#first-recording) | [Plugin](doc:unreal-plugin) and [capture profiles](doc:profiles) |
| Show Quest statistics | [Quest setup](doc:quest-setup) | [HUD graphs](doc:quest-hud), then optional [draw counters](doc:quest-counters) |
| Inspect detailed GPU evidence | [GPU sources](doc:gpu-desktop#distinguish-sources) | [Quest capture](doc:quest-capture) or the optional Windows collector |
| Solve a missing-data or display problem | [Troubleshooting](doc:troubleshooting) | Follow the symptom’s check, remedy and expected result |

## Use this manual {#use-this-manual}
Search at the top finds pages, examples and public API signatures. Use its content and code-language filters to narrow results; clear the filters to widen a search. A result can open the matching section directly. **Ctrl+K** opens the global search dialog. Expand a sidebar branch to see its sub-pages. Hover a title, or focus it with Tab, for its complete label and description. English / Français changes the manual language independently of the application.

Internal links open the relevant page or section. The browser’s Back/Forward follows visited pages; the reader keeps reading and sidebar positions. Explicit section links take you to that section. Previous/Next at the bottom follows the suggested learning path, independently of browser history. **My space** stores bookmarks and notes locally in this browser; export them before changing browsers or clearing storage. The theme menu offers light, dark and high-contrast choices.

Use the image controls to zoom, pan or enlarge an image inside this window. Escape reduces it. Diagrams also have an enlargement button and a collapsible text explanation. Controls are available on focus and touch screens. The screenshots show recorded examples; diagrams explain workflows and are not measurements from your recording.

The complete **Documentation/** folder comes with the application. Open **Documentation.html** directly, or use **Help > User manual / F1** on Windows and **Help** on Quest. Reading needs no account, server or connection. Both English and French contain the same complete manual.


## From capture to analysis {#capture-flow}

Workflow diagram. Only captured sources can be analyzed.

```diagram
{
  "type": "flow",
  "title": "From capture to analysis",
  "nodes": [
    {
      "id": "n0",
      "label": "Choose sources",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "Record target",
      "x": 310,
      "y": 0
    },
    {
      "id": "n2",
      "label": "Stop and finalize",
      "x": 310,
      "y": 140
    },
    {
      "id": "n3",
      "label": "Open container",
      "x": 0,
      "y": 140
    },
    {
      "id": "n4",
      "label": "Load providers",
      "x": 0,
      "y": 280
    },
    {
      "id": "n5",
      "label": "Select and inspect",
      "x": 310,
      "y": 280
    }
  ],
  "edges": [
    {
      "to": "n1",
      "from": "n0"
    },
    {
      "to": "n2",
      "from": "n1"
    },
    {
      "to": "n3",
      "from": "n2"
    },
    {
      "to": "n4",
      "from": "n3"
    },
    {
      "to": "n5",
      "from": "n4"
    }
  ],
  "description": "Follow the arrows in order; check sources and finalization before interpreting data. This diagram contains no measurements from your recording."
}
```


[Open a CyInsightLib .cytrace recording](doc:cytrace#open) without an Unreal analyzer.
