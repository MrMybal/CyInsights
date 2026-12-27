---
id: ai
title: AI Inspector, MCP and SDK
description: Local tools, external clients, permissions and compact evidence.
section: Reference / Developer API
order: 0
parent: developer-api
revision: 0421b3b113d1
previous: developer-api
next: api-session
kind: guide
---

AI Inspector lets you run the application's native analysis tools and review findings. Open **Tools**, choose an operation, inspect its parameters, then run it. Preparing the form does not execute the tool. The native tools do not require an external model, Python or an MCP client.

**Updating a Quest capture script** — Remove `meta_gpu.adb_path` from [capture_start](doc:operation-capture-start-capture-start) calls. Select the ADB executable in CyInsights or let the application detect it. You can still specify the target device and package.

## External connection {#external-connection}
1. Open **AI Inspector > Connection** and enable the local MCP/SDK bridge.
2. Copy the generated configuration into your MCP client. The native CyInsightsCli executable is already included; no runtime download or Python setup is needed.
3. Free is the default profile: copy the HTTP URL and connect without a token. All exposed operations are allowed, with argument validation. Choose Local controlled, Token only or Protected to retain other access rules.
4. Re-copy the PID/document connection after restarting or changing documents. Tokens in the private HTTP connection file must not be published.

## Local access profiles {#access-profiles}

| Profile | HTTP token | Operations |
| --- | --- | --- |
| Free (default) | None | All exposed operations |
| Local controlled | None | Application/capture gates |
| Token only | Required | All exposed operations |
| Protected | Required | Application/capture gates |

Select a profile in **Connection**. HTTP listens on `127.0.0.1`; Free clients need
only the displayed address. A profile change restarts the active HTTP endpoint,
so copy the new URL. Configurations with no explicit choice migrate to Free;
existing profile choices remain intact. Invalid explicit settings use Protected
without rewriting the original file. Validation and technical preconditions stay
active in every profile. Native provider terminal/file permissions are separate.

## Local discovery {#local-discovery}

When the bridge is enabled, `GET /.well-known/cymcp` on its HTTP listener
publishes only `CyInsights`, MCP server version `0.8.0`, protocol `mcp`, path
`/mcp` and the active profile's `requiresToken`. The announcement is public even
in Protected, without credentials, tool catalogue or trace data. It is not cached.
Origin/Host checks and actual endpoint authentication still apply.

CyMCPHub scans local listeners and identifies the server with `probe_local_mcp`;
CyInsights does not scan ports. Free/Local controlled are active, while Protected/
Token only are identified as requiring authentication. `/mcp` has a separate
handler; `/v1` retains its SDK command permissions and profile authentication.
Disabling the bridge closes this listener. Changing profiles requires copying
the new address.

A compatible Hub discovery client is needed to identify protected endpoints.
Updating this server does not update the separately installed Hub.

## Integrated assistant {#integrated-assistant}
Open **Assistant > Connection and options**, detect providers/local services, choose an explicit provider and model, then connect. The CyMCPSDK panel shows streamed Markdown, tool activity and errors, supports cancellation and provider-compatible attachments. Use an environment variable or a memory-only key. Saved conversations restore without resending turns. Model weights are not bundled; existing Codex, Ollama, LM Studio, llama.cpp and supported API profiles retain their own authentication and capabilities.

The 39 business operations and nine native job/resource utilities share one typed registry. Compact discovery, disk spool, TTL/cache, subscriptions, metadata-only performance logs and API context bytes are independent settings. Saving transport/storage settings requires restarting; reconnect for conversation changes. Full history remains saved when the API context window is reduced. Native agents manage their own context. No implicit summarizer is called.

Use job_start/job_status/job_result for durable results, job_list with offset/limit and job_cancel for cooperative cancellation. SDK chunk references expire, but saved job results remain available until explicit deletion. Follow a resource manifest's firstUri/nextUri to recover a large result fully. Expiration never replays actions. job_import can copy an existing JSON report after app control is enabled; old environments and databases are preserved.

Optional remote MCP endpoints need an explicit tool allowlist and token environment variable. They are never contacted by default. Outside loopback, HTTPS is required. The [native CLI and API reference](doc:developer-api) describes the public operations.

## Show evidence in the interface {#show-evidence}

Use Free/Token only, or enable **Allow AI application control** in a controlled
profile, to let the assistant use the native
interface actions: select and focus a time interval (`set_range`), highlight an
exact function (`filter_function`), open its histogram (`show_histogram`), show
an analysis panel (`focus_view`), pin a recorded counter (`pin_counter`) or
publish a finding (`publish_finding`). Try: "Find the slowest frames, show me the
interval and display the relevant counters."

Read-only analysis remains available without control. In Local controlled and
Protected, recording needs the separate capture permission. The assistant accesses
the declared operations and recorded sources: it does not control every button,
browse arbitrary files or automatically inspect all images and tile heatmaps.
Missing channels remain unavailable. Inspect capabilities before drawing conclusions.

Code Mode is enabled by default and lets the agent chain analysis APIs in the
application and return selected evidence. The documentation index is also enabled
by default; document bodies remain unloaded until requested. Explicit saved
`codeMode:false` and `documentation.enabled:false` settings opt out. Builds with
Code Mode disabled remain supported. It uses no external JavaScript process. Commands retain their
permissions; cancellation never undoes completed actions or stops a recording.

Compact clients can call `cy_tools_search` with `view:"categories"` to list
categories and function counts, then search within `category:"timing"`. Load the
required schema with `cy_tools_describe` and call names such as `timing.hotspots`
or `app.get_state`. The direct CLI retains names such as `get_state`.

Add `grep:{text:"Work",limit:10,context_lines:1}` to `cy_tools_call` for a native
filtered result. Follow its retained resource URI and next cursor through
`cy_resources_grep`, keeping the same filter. Reading the next page never reruns
the command. When the documentation index is enabled, `view:"documentation"`
lists the guide and manual. Only entries marked readable can be read with
`cy_resources_read`; links alone do not download documents.

Codex app-server and API providers receive dynamic tools. CLI providers that
require native MCP use their own configuration and the generated bridge
connection. Enter the adapter's `mcp_config_file` or `mcp_servers` in **Native
MCP settings JSON**, or configure the external CLI directly, then reconnect.

## Review an investigation {#compact-workflow}
Select a short suspicious interval before running an analysis tool. In **Method**, follow the proposed steps and check the resulting parameter form. Inspect a finding's frame range, units and source alongside [Frames](doc:frames) or [GPU evidence](doc:gpu-desktop). A probable cause remains a hypothesis.

Loading a provider can continue after a request is accepted; use the visible progress and availability state. Cancel loading if necessary. Stopping an analysis does not stop a remote recording: use **Stop remote trace** for that recording. Reports cannot recover channels absent from the capture.

## A focused investigation {#analysis-flow}

Summaries first; individual events support a finding.

```diagram
{
  "type": "flow",
  "title": "A focused investigation",
  "nodes": [
    {
      "id": "n0",
      "label": "Check sources/units",
      "x": 0,
      "y": 0
    },
    {
      "id": "n1",
      "label": "Find slow frames",
      "x": 310,
      "y": 0
    },
    {
      "id": "n2",
      "label": "Select short range",
      "x": 310,
      "y": 140
    },
    {
      "id": "n3",
      "label": "Inspect one domain",
      "x": 0,
      "y": 140
    },
    {
      "id": "n4",
      "label": "Compare good case",
      "x": 0,
      "y": 280
    },
    {
      "id": "n5",
      "label": "Evidence + limits",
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
