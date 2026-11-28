# Native AI and MCP discovery verification

Local Windows x64 verification, 26 November 2026. No GitHub workflow was run.

- CyMCPSDK **0.7.5**, revision `35d2d4fd85982d3d0ba278594e85fa37f325b4f2`,
  copied from the local SDK checkout and compiled from 61 unmodified source files.
- CyUI 1.2.0 remains pinned at `6ef01cfcdb197f3a89d64618ce5ef8818c704728`.
- libcurl 8.23.0 was compiled from the local SDK toolchain's source archive,
  SHA-256 `85477fe11408471285f38a601e7c6f53470d13be9a5a316919b071ad02e68213`,
  as static MSVC /MT with system Schannel, HTTP(S) only and no OpenSSL.

## Performed checks

A clean MSVC 2022 / Ninja build of the application, CLI and native components
passed all 32 CTest suites. Source dependency hashes were verified.

The application publishes `/.well-known/cymcp` through `LocalMcpEndpoint` on its
existing HTTP listener. Tests verify the exact five public fields, no credential
or tool catalogue, `Cache-Control: no-store`, and retained Origin protection.
`probe_local_mcp` identifies Free/Local controlled as active and Token only/
Protected as named authentication-required endpoints, without calling business
tools. Advertised token requirements refresh after a live profile change.

Five real application configurations were exercised: Free, Local controlled,
Token only, Protected, and Protected with application control enabled. HTTP MCP
clients performed reads and a real function-filter mutation; missing/incorrect
tokens and unauthorized mutations were rejected. Invalid arguments remain rejected.
Free requires only the URL. Named-pipe and connection-file CLI routes still work.

The ordinary `/v1` SDK commands retain their existing profile authentication.
A wrong-route SDK command on `/mcp` is rejected without changing UI state. An
independent transport fixture also verifies that Free MCP cannot unlock a
separately token-protected `/v1` API.

The existing chat fixture passed progressive rendering, an actual app filter
change, cancellation, history restoration, portable attachments and remote MCP
success/error handling. Native CLI help, 48-operation discovery, description,
headless CSV histogram, JSON output and error codes passed. Native provider
discovery returned 23 profiles. Durable jobs, cancellation/restart recovery,
UTF-8 chunk reconstruction, resource cache/notification invalidation, metadata-only
telemetry and full-history context projection remain covered by CTest.

## CyMCPHub comparison

The existing CyMCPHub 0.3.3 CLI binary detected Free automatically through local
TCP inventory, but did not list the protected application endpoint. Direct SDK
0.7.5 probing of the same protected endpoint passed.

The local Hub catalogue and CLI sources were then compiled in this application's
ignored test directory against SDK 0.7.5, without editing the Hub repository or
replacing its installed binaries. This CLI automatically found the real app in
Free (`verified`) and Protected (`authentication_required`), with server name
`CyInsights`, server version `0.7.5` and the actual process ID. No endpoint was
manually added to the Hub. Only the matched test endpoint was retained in reports.
The Hub GUI was not tested or updated; its installed binary needs its own update
to gain the compatible protected-server discovery.

## Reproduce

Provide a TLS-enabled libcurl development package via `CURL_ROOT` or
`CMAKE_PREFIX_PATH`; Windows static distributions require MSVC /MT libcurl.
After the usual local CMake build:

```powershell
ctest --test-dir build/McpDiscovery075 --output-on-failure
python Tests/NativeAiE2E.py --binaries bin/McpDiscovery075 --tests build/McpDiscovery075/CyNativeAiTests.exe --output build/NativeAiVerification
python Tools/prepare_dependencies.py
python Tools/check_publication.py --worktree
```

Add `--hub PATH_TO_CyMCPHubMcp.exe` to exercise actual Hub TCP discovery in
Free and Protected. Use a compatible Hub build. Tests create owned portable
settings, restore prior options and close only their own app processes.

The chat server is a local protocol fixture, not an inference model. Production
provider authentication/inference and other desktop platforms remain unvalidated.
The app panel was rendered/captured by its native test harness; the Hub check
uses its actual CLI/catalogue backend, not interactive GUI automation. No Quest
application, game, model weights or Unreal project were changed.

See [integration, profiles and discovery](AiIntegration.md).
