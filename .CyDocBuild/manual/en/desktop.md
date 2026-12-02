---
id: desktop
title: CyInsights on Windows
description: Analyze a recording from the first opening to a focused interval.
section: Guides
order: 10
revision: 8e9d618bab75
previous: welcome
next: install-desktop
kind: guide
---

Goal: open a recording, measure one slow interval and identify the next source to inspect. You need the [Windows application](doc:install-desktop) and a finalized `.cytrace`, `.utrace` or `.cycapture`. For `.utrace`, register a compatible licensed Unreal installation and wait for reader preparation.

## Your first investigation {#first-investigation}

```steps
{
  "items": [
    {
      "title": "Open the recording",
      "body": "Use **File > Open capture** or **Ctrl+O**. Select your finalized file and follow the loading progress.",
      "result": "A capture tab opens. **Session > Recorded sources** lists the sources received.",
      "troubleshooting": "If native preparation fails, follow [Register Unreal](doc:install-desktop#register-unreal). See [supported formats](doc:opening-traces#formats) for other recordings."
    },
    {
      "title": "Measure an interval",
      "body": "In the [timeline](doc:timeline#navigate), locate a slow frame. Drag left across the fine measurement ruler from A to B.",
      "result": "The ruler displays ordered start/end times and a duration. Frames and timing share the same viewport.",
      "troubleshooting": "Use Fit to recover the capture view. Right drag pans; the fine ruler selects a range."
    },
    {
      "title": "Inspect the suspected cost",
      "body": "Read [Frames](doc:frames#interpret-colors), then inspect [function durations](doc:functions#investigate-one-function) or [GPU sources](doc:gpu-desktop#distinguish-sources).",
      "result": "You can name a source, interval and unit for the observation. A neutral frame or missing track remains unattributed.",
      "troubleshooting": "If a source is missing, check [capture coverage](doc:troubleshooting#missing-stats-network-memory) before interpreting an empty panel."
    },
    {
      "title": "Compare a nearby good case",
      "body": "Choose an equivalent short interval, or use [Capture comparison](doc:comparison#compare-fairly) for a second recording.",
      "result": "Your finding records both intervals, their populations and units, plus the evidence supporting a probable cause.",
      "troubleshooting": "Different profiles or missing providers can prevent a fair comparison. Record that limit and collect a comparable capture."
    }
  ]
}
```

Use [counters](doc:counters), [tasks](doc:tasks) or [activities](doc:activities) to test a specific hypothesis. To make your own recording, follow [Record a game](doc:capture).


[CyInsightLib recordings](doc:cytrace) open directly and do not require Unreal reader preparation.
