# Changelog

## [0.2.2-alpha.13] - 2026-12-27
<!-- cyinstaller: severity=optional -->

- Keep receiving trace data during game stalls and save the native trace if Quest tile retrieval fails.
- Release temporary capture caches on close and clean up interrupted sessions at the next launch.
- Update CyUI to 1.3.0, recover from graphics device loss and isolate view errors.
- Reject JSON nesting beyond 256 containers. Reject nonempty `meta_gpu.adb_path` values in `capture_start` and use the desktop ADB selection or automatic detection.
- Update the English and French manual and both Quest APKs (Android version code 11).

## [0.2.2-alpha.12] - 2026-12-05
<!-- cyinstaller: severity=optional -->

- Integrate CyMCPSDK 0.8.0 with complete category discovery and schemas loaded on demand.
- Enable embedded Code Mode and the lazy application documentation index by default; keep explicit opt-outs and builds without Code Mode supported.
- Filter and page retained command results with native SDK grep, without replaying commands or invoking external tools.
- Keep one application-owned optional CyInsight session, static trace names and private arguments, scripts, links and results.
- Rebuild Windows installer, portable and updater payloads locally, plus Quest APKs with Android version code 10 and the existing certificate.

## [0.2.2-alpha.11] - 2026-12-04
<!-- cyinstaller: severity=optional -->

- Read CyTrace 1.1 with the standalone MIT CyInsightLib 0.1.1 reader, retaining format 1.0 compatibility.
- Keep coroutine/fiber scopes on logical lanes across thread migration and identify their wall-time durations.
- Show dynamic site categories, track runs, suspended time and scope diagnostics, including errors without a source site.
- Update the English/French CyDoc 0.2.0 manual and GitHub dependency pins.
- Rebuild Windows installer, portable and updater payloads, plus Quest APKs with Android version code 9.

## [0.2.2-alpha.10] - 2026-12-02
<!-- cyinstaller: severity=optional -->

- Open CyInsightLib `.cytrace` recordings directly, including CPU/GPU scopes, frames, counters and a structured trace journal.
- Keep CyInsightLib in its separate MIT repository and use its public reader target.
- Add optional `.cytrace` file association to Setup and update the bilingual CyDoc 0.2.0 manual.
- Rebuild Windows installer/portable/update payloads and Quest APKs with Android version code 8.
- Align the source pin with CyInstaller 0.1.1 already present in the published Alpha 9 packages.

## [0.2.2-alpha.9] - 2026-11-28

- Packaging correction (2026-11-29): use the real CyInsights folder and shortcut names; keep custom destinations, existing installation paths, user data, GitHub trust and validated Alpha 9 binaries.

<!-- cyinstaller: severity=optional -->

- Adopt the official CyInstaller 410d520 release in explicit GitHub mode without keys.
- Ship autonomous movable portable copies and their update payloads; preserve Data and installed profiles.
- Keep normal close/reopen, startup confirmation and rollback through each copy’s local engine.
- Update CyDoc to 0.2.0 with complete English/French learning paths and clearer diagnostics.
- Rebuild Windows x64 and Quest APKs from the current native AI/SDK sources.
- Document the explicit fresh-install migration required for Ed25519/root-trusted copies.

## [0.2.2-alpha.8] - 2026-11-27
<!-- cyinstaller: severity=optional -->

### Windows installation and updates
- Delegate Windows updates to the installation's CyInstaller engine and native update window.
- Preserve installed preferences and reopen capture paths after an accepted update.
- Provide signed release metadata, an offline Setup and an unmanaged portable archive.
- Keep stable updates as the default; Beta is an explicit option for test releases.

### Native AI
- Integrate CyMCPSDK 0.7.5 at revision 35d2d4f with public local MCP discovery.
- Preserve the Free default and the other explicit local access profiles.

## [0.2.2-alpha.7] - 2026-11-19
<!-- cyinstaller: severity=optional -->

- Previous native AI/SDK application baseline. Existing public release notes are
  retained under Docs/Release-0.2.2-alpha.7.md.
