<table width="100%">
  <tr>
    <td width="300" align="left" valign="top">
      <a href="https://mrmybal.github.io/CyInsights/">Website</a><br>
      <a href="https://mrmybal.github.io/CyInsights/Documentation.html#/en/welcome">Manual</a><br>
      <a href="https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Documentation.zip">Offline manual (EN/FR)</a><br>
      <a href="https://github.com/MrMybal/CyInsights">GitHub</a><br><br>
      <sub>README</sub><br>
      <a href="README.md">English</a> · <a href="README.fr.md">Français</a>
    </td>
    <td width="400" align="center" valign="middle">
      <a href="https://mrmybal.github.io/CyInsights/"><img src="Assets/Branding/cyinsights-logo-ui-v1.png" alt="CyInsights" width="128"></a>
    </td>
    <td width="300" align="right" valign="top">
      <p><sub>Application license</sub><br><a href="LICENSE"><strong>AGPL-3.0-or-later</strong></a></p>
      <p><sub>Version</sub><br><a href="Docs/Release-0.2.2-alpha.13.md"><strong>0.2.2-alpha.13</strong></a><br><strong>ALPHA</strong></p>
      <p><a href="https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.13"><strong>Download</strong></a><br><sub>Windows x64 · Quest arm64</sub></p>
    </td>
  </tr>
</table>

<h1 align="center">CyInsights</h1>

A native profiler for Unreal Engine developers and technical artists. Explore
CPU/GPU traces, frame statistics and recorded network, storage and memory activity
on one timeline. The standalone **CyInsightOVR** Quest app adds on-headset GPU
metrics and optional development-game profiling.

[CyInsightLib](https://github.com/MrMybal/CyInsightLib) is a standalone MIT C++17 instrumentation
library with live statistics and extensible `.cytrace` captures. It builds and
installs independently, without Unreal or other external libraries.
Its sources are maintained in that separate repository; CyInsights consumes it
as an [external dependency](Docs/CyInsightLib.md). CyInsights opens `.cytrace` recordings directly, with CPU/GPU timings, counters and a journal of logs/custom events; no Unreal analyzer is needed for this format.

> **ALPHA · 0.2.2-alpha.13**
>
> Alpha 13 keeps receiving trace data when the game stalls and saves the native
> trace if Quest tile retrieval fails. Closing a capture frees its temporary cache.
> Some hardware paths remain experimental. [Changes and limitations](Docs/Release-0.2.2-alpha.13.md) · [Report an issue](https://github.com/MrMybal/CyInsights/issues)

[![CyInsights CPU/GPU timeline with synchronized frames and recorded Quest GPU stages](Docs/Images/cyinsights-timeline.png)](Docs/Images/cyinsights-timeline.png)

## About CyInsights

Open a `.cytrace`, `.utrace` or `.cycapture`, find a slow frame and measure an interval.
Follow nested CPU/GPU scopes across threads, double-click a function to filter
its exact name, or open its duration histogram from the context menu. Timers,
callers/callees, counters, tasks and A/B comparisons help narrow the investigation.
Several traces can stay open and move into separate windows.

[![Function histogram for the interval selected on the CyInsights timeline](Docs/Images/cyinsights-function-histogram.png)](Docs/Images/cyinsights-function-histogram.png)

The optional Unreal plugin records configurable frame statistics and supports
remote development captures. Native Unreal GPU scopes remain the first source
of detail. Supported Quest captures can include Meta hardware GPU stages;
the optional Windows collector adds commands, resources and GPU timestamps.
Measured values, reconstructed relationships and unavailable data stay distinct.

[![Optional Windows GPU collector with a pass timeline and reconstructed resource dependencies](Docs/Images/cyinsights-gpu-passes.png)](Docs/Images/cyinsights-gpu-passes.png)

CyInsightOVR runs on the headset and starts its own GPU service. It offers system
counter curves, configurable HUD graphs and values, and optional tile heatmaps
and draw/triangle counters for supported, prepared Development Vulkan targets.
Custom Vulkan overlays do not work universally on unmodified commercial games.

## Features

- **Continuous analysis:** synchronized frames, pan/zoom, a range-measurement ruler,
  interval statistics, duration distributions and independent A/B ranges.
- **Recorded activities:** Unreal counters, frame-stat snapshots, tasks,
  network packets, file operations, loading and memory samples when captured.
- **GPU evidence:** native scopes, optional Meta Quest hardware stages,
  tile/image replay and optional Windows command inspection.
- **Responsive workflow:** background preparation, persistent disk indexes,
  visible progress and cancellation; five native themes and two control densities.
- **Configurable capture:** basic defaults, optional stat groups and GPU detail;
  texture/buffer readbacks are off by default. Incoming traces are analyzed after stop.
- **Local analysis and AI integration:** native AI Inspector tools and a guided
  analysis method, an integrated native assistant, CLI and MCP with 48 shared operations
  (39 business operations and nine job/resource utilities).
  Free is the default local profile; controlled and token-protected profiles remain available.
- **Illustrated offline manual:** CyDoc 0.2.0 with complete English/French guides,
  section search, learning paths, expandable diagrams, screenshots and public API
  references. Use **Help > User manual** / **F1** on Windows or **Help** in
  CyInsightOVR. Start with the [first investigation](https://mrmybal.github.io/CyInsights/Documentation.html#/en/desktop/first-investigation)
  or [first recording](https://mrmybal.github.io/CyInsights/Documentation.html#/en/capture/first-recording).
- **Managed Windows updates:** CyInstaller provides GitHub/HTTPS/SHA-256 releases, its native
  update window and rollback. Stable is the default; Beta is explicit. Quest
  retains stable-only APK updates. [Installation and migration](Tools/CyInstaller/README.md).

---

## Installation

### Windows desktop

**Updating from Alpha 12?** Finish any capture or analysis, open **Help > Updates**
and select **Beta**. Choose **Update** to keep your current folder and settings.
For a first installation, use Setup or the complete portable ZIP below.

Setup defaults to `%LOCALAPPDATA%/Programs/CyInsights` and lets you choose another folder. Existing installations stay at their current paths. See [safe relocation and occupied destinations](Docs/Updates.md).

1. Choose the [Windows installer (.exe)](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-setup.exe)
   or the [portable edition (.zip)](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-portable.zip).
2. Run Setup for a per-user installation with Start menu shortcuts, or extract
   the **whole portable archive** and start `CyInsightsApp.exe`. The portable
   edition keeps its settings, layout, logs and caches in its adjacent `Data/`
   folder. Keep the complete documentation, helper tools and license notices.
3. Use **Open capture**. For `.utrace` analysis, register your licensed Unreal
   installation in **Session > Native analyzer > Add engine** using its root folder.

Native timing/task/activity readers are prepared automatically in the background
and cached per engine. Preparation needs a compatible licensed UE 5.5–5.8 and the
Visual Studio C++/CMake tools; UE 5.8 needs MSVC 14.44. It builds our adapters,
not Unreal. The CSV timing bridge remains available if native preparation cannot
finish. No Unreal binaries are bundled. See the
[first-launch and packaging guide](Docs/GitHubRelease.md).

The [Windows editions checksums](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/SHA256SUMS.txt)
cover all release packages. Their exact source commit is recorded in the release
manifest.

The published desktop build targets **Windows x64**. No Linux/macOS desktop
package is provided.

### Quest: CyInsightOVR

1. Install **one** Android arm64 APK:
   [Standard](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Standard-arm64.apk)
   or [Vulkan — experimental heatmap and draw counters](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Vulkan-arm64.apk).
2. Open **CyInsightOVR** from the Quest app library / **Unknown Sources**.
   Its GPU service starts from the app, including after a headset reboot.
3. Configure metrics and **Display & HUD**. Meta HUD controls and external Vulkan
   layers need a one-time developer authorization; the
   [complete Quest bundle](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-arm64.zip)
   includes the optional installer and instructions.

Ordinary system-counter use does not need Unreal or a running PC helper.
Custom Vulkan counters and heatmaps require the Vulkan variant and a supported
debuggable target prepared for its layer. The
[Quest setup manual](https://mrmybal.github.io/CyInsights/Documentation.html#/en/quest-setup)
explains authorization, target reopening and firmware limits.

### Optional Unreal plugin and AI SDK

- [Unreal plugin sources](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Unreal-Plugins-Source.zip):
  copy `Plugins/CyInsights` into your project's `Plugins` directory and compile
  with your licensed engine. Sources target **UE 4.27 and 5.0–5.8**; consult the
  [compatibility matrix](Docs/UnrealCompatibility.md) for actual validation.
  Editor, Debug, DebugGame and Development clients are supported configurations;
  Shipping, Test and Server are excluded. Configure **Project Settings > Plugins > CyInsights**.
- **Native assistant, CLI and MCP:** CyMCPSDK 0.7.5 is compiled into the app. Open **AI Inspector > Assistant** for providers/local models or **Connection** for external MCP. CyInsightsCli ships with the app; no Python runtime installation is needed. The same 39 business operations and nine job/resource utilities share native permissions. See the [native integration guide](Docs/AiIntegration.md).

Use the [versioned alpha release](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.13)
for downloads and checksums. Alpha builds are listed on the
[complete Releases page](https://github.com/MrMybal/CyInsights/releases).

## Analyze and show evidence with the assistant

Open **AI Inspector > Assistant**, detect a provider or local service, select a
model and connect. Your existing authentication is used; model weights are not
included. Responses stream into the chat, which supports cancellation, saved
conversations and compatible attachments.

The default **Free** local profile lets the assistant select/focus a time
interval, highlight a function, open a histogram, show analysis panels and pin
recorded counters without additional permission prompts. Local controlled,
Token only and Protected remain available in **Connection**. Controlled profiles
retain separate application-control and capture permissions. Argument validation
and capture availability still apply; access uses declared operations, not
unrestricted desktop/file access or automatic image inspection.

For an external AI, enable the bridge in **Connection** and copy the native MCP
configuration, or connect to the displayed loopback HTTP URL with no token in
Free. Existing configurations without an explicit profile migrate to Free; explicit
profile choices are preserved. The included CLI also works from a terminal:

```powershell
.\CyInsightsCli.exe list
.\CyInsightsCli.exe describe histogram
.\CyInsightsCli.exe invoke get_state --pid 1234 --document 0
```

See the [integration guide](Docs/AiIntegration.md) for all 48 operations,
permissions, headless timing CSV analysis, durable jobs and transport settings.

## Source, build and required libraries

<details>
<summary>Build the Windows application and optional components</summary>

Use Windows x64, Visual Studio 2022 with the C++ desktop workload, CMake 3.24+,
Ninja, Python 3.11+ and Node.js 22+ with npm. The native application uses C++20.
Application/SDK sources are pinned in the repository; no separate CyGPUInspector
checkout is needed. HTTP requires libcurl development files with TLS. On Windows,
use static libcurl built with MSVC /MT and Schannel (8.23.0 tested), then set
`CURL_ROOT` to its installation prefix before configuring. The delivered app
contains the static HTTP dependency.

CMake also needs Git and network access on the first configuration to fetch the
pinned MIT CyInsightLib revision. An installed package or a local checkout can
be used for [offline builds](Docs/CyInsightLib.md).

```powershell
git clone https://github.com/MrMybal/CyInsights.git
cd CyInsights
python Tools/prepare_dependencies.py
npm --prefix .CyDocBuild ci --omit=peer --ignore-scripts
$env:CURL_ROOT = "C:/Dev/libcurl-static"
./build.cmd Release
```

Start `bin/Release/CyInsightsApp.exe`. Node.js/npm compile the manual during
builds; the installed reader needs neither. Preserve its complete
`Documentation/Documentation.html` and `Documentation/DocData/` export.

For CMake directly, use an x64 Visual Studio developer prompt:

```powershell
cmake -S . -B build/Local -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/Local --target CyInsightsApp CyCaptureTool CyComponentTests
ctest --test-dir build/Local --output-on-failure
```

`./build.cmd Release --compile-only` compiles without linking/launching the UI;
`./build.cmd Release --tests-only` runs native component tests. `CYINSIGHTS_VS`
can select an installed Visual Studio directory. Optional Quest fake-runtime
tests need OpenXR headers through `UE_OPENXR_INCLUDE_DIR` or
`CYINSIGHTS_OPENXR_INCLUDE`.

CyUI 1.3.0 supplies Core, Canvas, Plots, Timeline, Nodes, Inspector, Images and
Diagnostics on desktop; Quest uses a smaller subset. Audio, Gallery, browser and
code-editor dependencies are excluded. See the [modular integration](Docs/CyUIMigration.md).

- **Quest APKs:** `python Quest/CyInsightOVR/build.py` uses Android SDK 34,
  build-tools 35.0.1, NDK 27.2 and Android Studio JBR. See the
  [Quest build and signing guide](Quest/CyInsightOVR/README.md#build-and-install).
- **Windows GPU collector:** optional, built separately with
  [Tools/WindowsCollector](Tools/WindowsCollector/README.md). The external
  add-on-capable ReShade runtime is configured separately. Our modules and
  collector do not launch the CyGPUInspector application.
- **Documentation:** `python Tools/build_docs.py`; see the
  [documentation build guide](.CyDocBuild/README.md).
- **Website:** `python Tools/build_site.py`; see [Site/README.md](Site/README.md).
- **Distribution:** see [release packaging](Docs/GitHubRelease.md) and
  [update behavior](Docs/Updates.md).
- **Windows distribution formats:** build the per-user Setup EXE and a Portable
  ZIP with its own `Data/` folder using the [Windows packaging guide](Tools/WindowsInstaller/README.md).

</details>

---

## License

**The CyInsights application uses [AGPL-3.0-or-later](LICENSE).** Our Unreal
plugin, native-reader adapters, Windows collector and shared in-process Core/API
have their own **MIT** component licenses. These do not replace the application's
license or Epic's terms. See the [licensing scope](Docs/Licensing.md).

### Libraries and external prerequisites

| Library · source | License · terms | Use / scope |
| --- | --- | --- |
| [Dear ImGui](https://github.com/ocornut/imgui) | [MIT and embedded notices](LICENCES/DearImGui/LICENSE.txt) | Native desktop and Quest interface; pinned 1.93 WIP snapshot. |
| [CyUI 1.3.0](https://github.com/MrMybal/CyUI) | [MIT — included text](LICENCES/CyUI-MIT.txt) · [pinned upstream license](https://github.com/MrMybal/CyUI/blob/5a6254d8a162e560662e85d24043883ef0c1f895/LICENSE) | Selected native UI modules. |
| [CyDoc 0.2.0](https://github.com/MrMybal/CyDoc/tree/9837f815cdaa67e3206f68e15d04f4700f040dbf) | [MIT](LICENCES/CyDoc-MIT.txt) | Offline HTML reader and build-time compiler; only the image media module is included. |
| [CyGPUInspector components](https://github.com/MrMybal/CyGPUInspector) | [Analysis: AGPL-3.0-or-later](ThirdParty/CyGPUInspector/LICENSE) · [Core: MIT](ThirdParty/CyGPUInspector/CyGPUInspectorCore/LICENSE) | Vendored analysis/session and shared IPC/format code; no separate application required. |
| [ReShade SDK](https://github.com/crosire/reshade) | [BSD-3-Clause](LICENCES/ReShade-SDK/LICENSE.md) · [overlay ImGui: MIT](LICENCES/DearImGui-ReShade/LICENSE.txt) | Headers for the optional Windows collector. The external runtime DLL is not included; its [separate notices](LICENCES/ReShade/LICENSE-ReShade.txt) apply. |
| [CyMCPSDK 0.7.5](https://github.com/MrMybal/CyMCPSDK) | [MIT](LICENCES/CyMCPSDK-MIT.txt) · [notices](LICENCES/CyMCPSDK-ThirdParty.md) | Native assistant, shared typed registry, CLI and MCP. |
| [libcurl](https://curl.se/libcurl/) | [curl license](LICENCES/libcurl/COPYING) | HTTP(S) transport; Windows build uses static libcurl and system Schannel TLS. |
| [CPython](https://github.com/python/cpython) | [PSF and component terms](LICENCES/Python-Build.txt) | External build/documentation interpreter; no Python runtime in the application. |
| [OpenXR](https://github.com/KhronosGroup/OpenXR-SDK) | [Apache-2.0](LICENCES/OpenXR.txt) | Quest/native integration prerequisite; engine/SDK headers are supplied separately. |
| [Unreal Engine](https://www.unrealengine.com/) | [Epic terms and integration scope](Docs/Licensing.md#unreal-engine) | External licensed plugin/native-reader prerequisite; no Epic source, libraries or binaries are bundled. |
| [CyInstaller 0.1.0](https://github.com/MrMybal/CyInstaller) | [MIT](LICENCES/CyInstaller-MIT.txt) | Windows Setup, GitHub/HTTPS/SHA-256 verification, native updates and rollback. |

The manual's compiler uses marked, PrismJS and esbuild at build time, with their
notices retained in the exported documentation. Build tools and platform SDKs
keep their respective terms. This table indexes the main components; retain the
[complete component inventory](THIRD-PARTY-CyGPUInspector.md), `LICENCES/`, the
reader's dependency notices and the corresponding source/build scripts supplied
with distributions. No affiliation with Epic, Meta or ReShade is implied.

## References and links

- [English manual](https://mrmybal.github.io/CyInsights/Documentation.html#/en/welcome) · [Manuel en français](https://mrmybal.github.io/CyInsights/Documentation.html#/fr/welcome).
- [Troubleshooting](https://mrmybal.github.io/CyInsights/Documentation.html#/en/troubleshooting). Offline: open `Documentation/Documentation.html` with its complete `DocData/` folder; assistant guidance stays in the separate `Documentation/DocAI.md`.
- [Product website](https://mrmybal.github.io/CyInsights/) · [Présentation en français](https://mrmybal.github.io/CyInsights/?lang=fr).
- [Source repository](https://github.com/MrMybal/CyInsights) · [Releases](https://github.com/MrMybal/CyInsights/releases) · [Issue tracker](https://github.com/MrMybal/CyInsights/issues).
- [Quest app](Quest/CyInsightOVR/README.md) · [Unreal plugin](Plugins/CyInsights/README.md) · [MCP/SDK](AI/README.md).

Windows installed and portable copies use their own `_cyinstall` updater. GitHub mode has no Ed25519 publisher signature. [Migration and preserved data](Docs/Updates.md).
