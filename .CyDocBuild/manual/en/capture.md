---
id: capture
title: Record a game
description: Prepare the plugin, select sources and record only what you need.
section: Guides
order: 20
revision: 50c64d12f871
previous: welcome
next: unreal-plugin
kind: guide
---

Goal: record a short gameplay sequence and open a finalized file for analysis. You need the [Unreal plugin](doc:unreal-plugin) compiled for your engine/platform, an Editor or supported development client, and a reachable target. The normal plugin port is **41855**.

## Make a first recording {#first-recording}

```steps
{
  "items": [
    {
      "title": "Connect to the target",
      "body": "Run the intended game. In **Session**, enter its LAN IPv4 address and choose **Connect to device**.",
      "result": "The plugin responds with its defaults and capabilities.",
      "troubleshooting": "If no response arrives, check [connection and zero-byte capture](doc:troubleshooting#capture-stays-at-zero-bytes)."
    },
    {
      "title": "Choose a light profile",
      "body": "Keep **Use plugin project defaults**, or copy those defaults for this capture. Enable only the sources needed for the question. See [Profiles](doc:profiles).",
      "result": "The selected options match the intended CPU/GPU or activity analysis.",
      "troubleshooting": "Extra channels require the corresponding build instrumentation; an enabled option cannot create an unsupported source."
    },
    {
      "title": "Record and stop",
      "body": "Choose **Start remote trace**, reproduce the short sequence, then **Stop remote trace**.",
      "result": "Received bytes progress while recording; stopping finalizes the recording before analysis.",
      "troubleshooting": "Stop a failed recording before retrying. For Quest, keep the scene visible and headset awake; see [combined Unreal/Meta capture](doc:quest-capture)."
    },
    {
      "title": "Check what was captured",
      "body": "Open the finalized file if it was not opened automatically. Inspect **Session > Recorded sources**, then follow [Your first investigation](doc:desktop#first-investigation).",
      "result": "The sources and load state support the question you want to investigate.",
      "troubleshooting": "If a channel is missing, revise the [profile](doc:profiles) and record again. Old recordings cannot gain missing channels."
    }
  ]
}
```

For detailed Quest hardware stages, complete [Unreal and Meta capture preparation](doc:quest-capture) before recording. Detailed profiling and images add overhead; compare final performance with a light capture.

## When the game stops responding {#stalled-game}

If the game pauses at a breakpoint or during loading, watch the byte count in **Session**. CyInsights continues to receive data while it waits for the game. Resume the game or wake the headset before starting another recording. During recording, 120 seconds without a reply or new data can end the session. A failed transfer leaves a partial trace.

If the final Quest tile transfer fails, open the saved `.cycapture` and check **Session > Recorded sources**. The `quest.ovr.tiles` entry shows `unavailable` and the reason. You can still analyze the native trace.
