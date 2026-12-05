# CyMCPSDK 0.8.0 — local validation

Verified on 5 December 2026. SDK tag `v0.8.0`, commit
`ba03f643fd8173f9aae4e0b1b0e9c313300fe3a5`. The 105-file snapshot matches
the exact upstream Git blobs; `Tools/prepare_dependencies.py` passes.
QuickJS-NG is pinned to `d7215b0ad3fc2c562e8317fd9bca058fd4863804`.
CyInsightLib remains 0.1.1 at
`bc844721f2c1be0d037cc506be4f7d0d921329a4`, verified clean locally.

Alpha 12 enables Code Mode and the metadata-only documentation index by default.
Its rebuilt Windows binaries passed 34/34 suites in both build variants and the
real-application default-settings test without explicitly enabling either feature.
Document reads remain lazy. Both Quest APKs were rebuilt with version code 10
and the existing signing certificate.

## Application builds and parallel tests

MSVC 19.40 / Ninja / Release, static MSVC runtime and libcurl 8.23.0 with
Schannel. Two independent full Windows application/CLI builds passed all
**34/34 CTest suites with `--parallel 6`**:

- Code Mode ON, SDK/host instrumentation ON, one shared CyInsightLib DLL.
- Code Mode OFF, instrumentation OFF, no JavaScript engine/runtime dependency.

Logs: `.build-cymcp080/app-on-final.log` and `app-off-final.log`.
The parallel run exposed an existing capture-test deadline reused for startup
and shutdown. The test now independently bounds shutdown with its existing
Wait helper; capture behavior was unchanged. SDK/application tests retain their
ordinary bounds. A transient SDK CPU-budget failure during simultaneous builds
did not recur in the final parallel run; no upstream test or VM limit was changed.

## Portable gateway and SDK tests

The application-owned `AiGateway.cpp` is compiled by `Tests/AiGateway`, using
the real 39-operation catalogue and the SDK's own offline suites.

| Target | Code Mode | Insight | Result |
| --- | --- | --- | --- |
| Windows x64, MSVC 19.40 | ON | ON, shared runtime | 7/7, CTest parallel 6 |
| Windows x64, MSVC 19.40 | OFF | OFF | 6/6, CTest parallel 6 |
| Linux x64, Ubuntu 24.04 / GCC 13.3 / WSL | ON | ON, shared runtime | 7/7, CTest parallel 6 |
| Linux x64, Ubuntu 24.04 / GCC 13.3 / WSL | OFF | OFF | 6/6, CTest parallel 6 |
| Android ARM64, NDK 27.2 / API 26 target | ON | OFF | Gateway + six SDK suites passed |
| Android ARM64, NDK 27.2 / API 26 target | OFF | OFF | Gateway + five SDK suites passed |

Android binaries actually ran on Quest 3, Android API 34. No APK, game or
Unreal project was changed. Only two owned temporary device directories were
used and then removed. Linux builds used an exact archive of the final portable
sources and pinned offline dependencies on the Linux filesystem after slow
shared-volume builds were stopped. This validates the portable gateway, not
a Linux/Android port of the Win32 profiler interface.

Coverage includes complete category counts and pagination, category/text filters,
on-demand schema loading, simple and sequential API calls, multi-call embedded
JavaScript and selected return values, four concurrent VMs, original identity,
access/schema refusals and cancellation. Native grep checks literal ASCII case
folding, context, cursor pagination, a single original invocation and cross-owner
handle denial. Invalid filters are rejected before invoking the command.

Documentation tests verify that index discovery never calls the read callback,
explicit reads do, the guide is readable, a disabled index stays absent, and a
custom PDF link is discoverable without being downloaded. Shared-session tests
check that private arguments, principal, scripts, document contents and links
never appear in capture bytes; the SDK insight suite also reads a real capture.

## Real application, CLI and MCP

`Tests/NativeGatewayE2E.py` passed with both Windows variants. Each run creates
and closes its own portable application copy. It verifies all 48 operations,
category search, lazy AI guide reading, paginated retained results, and controlled
mutation denial. Both PID/named-pipe and URL/HTTP targets were exercised through
the native stdio MCP proxy. The proxy advertises the actual application's five
or six schemas, including embedded execution only when enabled.

`Tests/NativeAiE2E.py` passed against the final binaries: native headless CSV
analysis, CLI/schema error codes, HTTP/stdio MCP, four access profiles, streaming
chat protocol fixture, a real UI filter mutation, cancellation, restored history,
attachments and explicit remote tool allowlists. The fixture now rejects non-chat
discovery probes with HTTP 400. These are protocol tests, not paid-model inference
or new CLI-provider authentication tests. No GitHub workflow or publication ran.

Reports: `.build-cymcp080/e2e-on/result.json`, `e2e-off/result.json` and
`native-e2e-final/result.json`. The 150-page English/French manual was rebuilt
through the existing CyDoc toolchain and its documentation suite passed.

## Gitleaks

Gitleaks **8.30.1**, repository `.gitleaks.toml`, complete tracked/new source
inventory, `--redact`: **no leaks found**. Generated binaries, ignored user data
and build trees were excluded. The final scan includes this validation note and
all 1,257 tracked/new source files. Alpha 12 report:
`build/Release-0.2.2-alpha.12/gitleaks-source.json`.

## Reproduce

For full Windows builds, use the project's MSVC/Ninja environment, a TLS-enabled
libcurl package, and separate build/output directories for the two configurations:

```powershell
cmake -S . -B build/Mcp080On -G Ninja -DCMAKE_BUILD_TYPE=Release -DCYMCP_BUILD_CODE_MODE=ON -DCYMCP_ENABLE_INSIGHT=ON -DCMAKE_PREFIX_PATH=PATH_TO_CURL
cmake --build build/Mcp080On --target CyInsightsApp CyInsightsCli CyComponentTests --parallel 6
ctest --test-dir build/Mcp080On --output-on-failure --parallel 6
# Repeat with both optional flags OFF in build/Mcp080Off.
```

For portable validation, configure `Tests/AiGateway` instead of `.`. Supply
`CYMCP_QUICKJS_SOURCE_DIR` and `FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB` for offline
ON builds. Android additionally uses the NDK CMake toolchain and a copied
`operations.json` argument. See [integration and options](AiIntegration.md).
