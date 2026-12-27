---
id: opening-traces
title: Open and manage recordings
description: Formats, tabs, detached windows and background loading.
section: Guides
order: 3
parent: desktop
revision: 27675a5bc66d
previous: install-desktop
next: timeline
kind: guide
---

Use File > Open capture or Ctrl+O. Multiple recordings open in independent tabs. The tab context menu can detach a capture to a native window. Each document keeps its own viewport, filter, selection and analysis. Closing a document does not delete its source.

## Formats {#formats}
- .cytrace: [CyInsightLib recording](doc:cytrace), imported directly with timing, frames, counters and structured logs; no Unreal analyzer.
- .utrace: original Unreal trace, decoded through available native readers/export providers.
- .cycapture: versioned container for available Unreal timing, optional Meta GPU events, counters and tile/image recordings.
- .pftrace: supported Meta/Perfetto source, not automatically a complete Unreal session.
- .cyovr: companion tile snapshot; not a full Unreal timing session by itself.

Preparation runs in the background. Check progress or cancel the current analysis before starting another. CyInsights builds a temporary disk index each time you open an Unreal trace. It removes intermediate exports once the index is ready and frees the cache when you close the capture. After an interrupted session, the next launch cleans up abandoned caches while leaving active sessions alone.

Original traces remain read-only. Indexes, exports and containers are separate files. Incoming .utrace data is finalized before native analysis; received byte counts alone are not live decoded frame analysis.

Next: [Timeline](doc:timeline), [Counters](doc:counters), [Comparison](doc:comparison).


## Actual CPU/GPU timeline {#timeline}

Recorded application view: frames, nested scopes and available GPU stages share an axis. Example trace, not your current result.

```image
{"id": "timeline", "src": "assets/cyinsights-timeline.png", "alt": "Actual CPU/GPU timeline", "controls": "minimal"}
```
