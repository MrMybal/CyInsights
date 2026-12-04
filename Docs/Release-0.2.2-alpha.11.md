# CyInsights 0.2.2 Alpha 11

**Windows x64 and Quest arm64 · ALPHA**

## CyTrace 1.1 and scripted workloads

- Use the standalone MIT CyInsightLib **0.1.1** reader for both trace formats 1.0 and 1.1.
- Keep each coroutine/fiber on one logical timing lane when execution resumes on another thread.
- Preserve runtime site categories and source locations. Coroutine lane and function labels include **[wall time]**: their duration includes suspension and is not measured CPU execution time.
- Inspect coroutine scopes, track runs, suspended time and scope/track diagnostics in **Trace journal**. For a track run, the suspension field describes the gap before that run.
- Open diagnostics without a source site, retain their code/message/reported count and select the first scope/track error automatically.
- Continue opening legacy 1.0 recordings, exact counters, structured logs and caller-timed GPU zones.

## Installation and updates

The rebuilt Windows Setup, portable edition and updater payloads carry version
**0.2.2-alpha.11**. Managed Alpha 10 copies can update through **Help > Updates**
with **Beta** selected. Stable continues to exclude prereleases. Installed
profiles, portable Data, installation paths and update preferences are preserved.

CyInstaller **0.1.1** keeps the existing GitHub HTTPS/SHA-256 trust mode.
Windows Authenticode signing is not claimed. The complete English/French manual
uses CyDoc **0.2.0** and explains logical tracks and suspended time.

Standard and experimental Vulkan Quest APKs are rebuilt with Android version
code **9** and the existing certificate. This release adds no Quest profiling feature.

## Limits

GPU times are supplied by the recording application; this update adds no graphics
query SDK. Unaligned GPU clocks remain identified. Coroutine wall durations must
not be interpreted as CPU occupancy. Unreal `.utrace` still requires the installed
licensed analyzer/native readers. No Linux/macOS desktop package is provided;
Quest execution on a physical device remains unverified for this release.
Old root-trusted or unmanaged copies keep the [documented migration procedure](Updates.md).

[Downloads](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.11) ·
[Issues](https://github.com/MrMybal/CyInsights/issues)
