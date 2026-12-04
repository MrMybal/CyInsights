---
id: cytrace
title: CyInsightLib recordings
description: Open .cytrace timings, counters and structured logs without Unreal.
section: Guides
order: 4
parent: desktop
revision: 09d32e19df03
previous: opening-traces
next: timeline
kind: guide
---

## Open a CyInsightLib recording {#open}

Use File > Open capture or Ctrl+O and select a finalized `.cytrace`. The file
opens directly without registering an Unreal engine or compiling native Unreal
readers. The application builds its paged index in the background; progress and
cancellation stay available. The original recording is not modified.

CPU scopes, calibrated GPU zones and recorded frame marks share the timeline.
Counters and tracked values retain their numeric types. Use the existing timing,
frame, counter and function-duration views for the data present in the file.
Frame IDs are supplied by the recording application; they are not inferred Unreal frames.

Format **1.1** recordings from CyInsightLib **0.1.1** also contain dynamic site
categories and logical coroutine/fiber tracks. A coroutine keeps one lane when
it resumes on another thread. Its lane and function labels include **[wall time]**:
that duration includes suspension and is not measured CPU execution time.
Format 1.0 recordings remain supported.

## Inspect messages and custom data {#journal}

**Trace journal** opens for this format. Reopen it from the view menu if hidden.
Rows show time, thread, level/kind, category/name and message. Select a row to
inspect its type ID, version, encoding, schema and payload bytes. Double-click
a CPU-clock event to locate it on the timeline. Unknown application types keep
their content; schema and payload data are not executed.

Uncalibrated GPU zones remain marked **GPU clock** in the journal and are not
placed on an invented CPU timeline. A capture's completion/loss state remains
visible; a missing completion record is not presented as zero measured loss.

The journal also lists coroutine scopes, track runs and scope/track errors.
Select a scope to read its wall duration and suspended time. For a track run,
the suspension field describes the gap **before** that run. Unavailable suspension
data stays marked unavailable. Rows retain the emitting thread, logical track,
dynamic category and source location where supplied. The first scope/track error
is selected automatically; its code, message and reported count remain visible,
including diagnostics without a source site.

## Produce your own recordings {#record}

Use the separate MIT [CyInsightLib](https://github.com/MrMybal/CyInsightLib) in your
C++ applications and libraries. Its [GitHub integration guide](https://github.com/MrMybal/CyInsightLib/blob/main/docs/Integration.en.md)
explains one shared runtime, application-owned sessions and compile-time trace
modes. The example produces CPU scopes, counters, logs and synthetic GPU data.
The library receives GPU times from the caller; it does not supply graphics queries.

## If opening fails {#limits}

Check that this is a CyInsightLib `.cytrace`, not a renamed `.utrace` or arbitrary
log file. Finalize the recording and retry. A truncated recording or corrupt
chunk can produce an import warning/error; retain that diagnostic and the source
file. Unsupported or absent sources remain absent. This format's journal does
not add general Unreal log/memory-provider decoding.
