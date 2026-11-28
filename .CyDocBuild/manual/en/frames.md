---
id: frames
title: Frames and probable causes
description: Budgets, active work, waits and diagnostic colors.
section: Guides
order: 5
parent: timeline
revision: 3ed1abba20e0
previous: timeline
next: functions
kind: guide
---

Frames follows the timing viewport. Choose the target budget: 60 FPS is about 16.67 ms, 72 FPS 13.89 ms, 90 FPS 11.11 ms. Slow-frame navigation finds candidates; it does not prove their cause.

## Interpret colors {#interpret-colors}
A cause background highlights suspected GameThread, RenderThread, GPU or mixed bottlenecks when enough evidence exceeds the budget. Neutral means no attributed cause, not proof that everything is fast. Scope category colors are independent of this diagnostic background.

Recognized waits/pacing are separated from active work. EngineLoop/Frame durations may include synchronization or idle time. Compare active intervals and known waits. A long wait on one thread may be a consequence of another thread or the GPU.

## Pipeline limits {#pipeline-limits}
CPU and GPU can process different frames concurrently. A GPU scalar observed during a game frame may be delayed and does not establish exact GPU execution-frame identity. Parent scopes overlap children. Nested inclusive totals across threads are not utilization percentages.

Use a short interval, investigate the suspected domain, compare several bad frames with a nearby good interval and verify with a controlled capture. See [GPU evidence](doc:gpu-desktop) and [Comparison](doc:comparison).


## Pipelined work and waits {#cpu-gpu}

Conceptual pipeline. Adjacent bars need not describe one execution frame.

```diagram
{
  "type": "flow",
  "title": "Pipelined work and waits",
  "nodes": [
    {
      "id": "n0",
      "label": "Game frame N",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "Render can lag",
      "x": 310,
      "y": 0
    },
    {
      "id": "n2",
      "label": "GPU can lag again",
      "x": 620,
      "y": 0
    },
    {
      "id": "n3",
      "label": "Wait is not work",
      "x": 0,
      "y": 160
    },
    {
      "id": "n4",
      "label": "Check actual clocks",
      "x": 310,
      "y": 160
    },
    {
      "id": "n5",
      "label": "Test the cause",
      "x": 620,
      "y": 160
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
      "to": "n4",
      "from": "n3"
    },
    {
      "to": "n5",
      "from": "n4"
    }
  ],
  "description": "Top: work stages that may overlap across different frames. Bottom: the verification process. Arrows do not encode durations or exact frame alignment."
}
```
