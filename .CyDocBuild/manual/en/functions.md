---
id: functions
title: Functions, callers and histograms
description: Exact-name filters, duration distributions and example events.
section: Guides
order: 6
parent: timeline
revision: 13417fdf5461
previous: frames
next: comparison
kind: guide
---

Timers gives function counts and timing aggregates. Inclusive time includes nested children; exclusive time excludes known child intervals. Derived exclusive cost depends on the recorded nesting. Summing every inclusive row is not total frame time.

## Investigate one function {#investigate-one-function}

```steps
{
  "items": [
    {
      "title": "Choose the population",
      "body": "Select a short suspicious interval, then double-click a scope or use its exact-name filter.",
      "result": "The selected range and exact function name identify the population.",
      "troubleshooting": "If nothing matches, check spelling, provider availability and the active range."
    },
    {
      "title": "Open the histogram",
      "body": "Right-click the scope and choose **Histogram of this function**.",
      "result": "The panel shows occurrence count, duration bins and available percentiles.",
      "troubleshooting": "A missing timing provider or an interval with no occurrences produces no distribution."
    },
    {
      "title": "Inspect examples",
      "body": "Select a duration bin and locate the returned example events on the timeline.",
      "result": "You can relate a costly occurrence to its recorded nesting and frame context.",
      "troubleshooting": "Aggregated views may require zooming to individual scopes."
    },
    {
      "title": "Compare intervals",
      "body": "Change the range, verify the panel’s interval/filter and compare the distribution.",
      "result": "You compare the same function with explicit intervals and occurrence counts.",
      "troubleshooting": "Double-click empty timing space to clear an unintended exact-name filter."
    }
  ]
}
```

A duration histogram describes occurrences, not a time-series curve. A low average can coexist with a few costly calls. Percentiles concern the selected population and are unstable with few samples. Caller/callee relationships depend on provider/nesting; aggregated views can require zooming to individual scopes.

Double-click empty timing space to clear the exact-name filter. See [Comparison](doc:comparison) for separate captures and [Tasks](doc:tasks) for queue delays.


## Actual function histogram {#histogram}

Recorded application view: a function distribution in a selected interval. Values belong to that example trace.

```image
{"id": "histogram", "src": "assets/cyinsights-function-histogram.png", "alt": "Actual function histogram", "controls": "minimal"}
```
