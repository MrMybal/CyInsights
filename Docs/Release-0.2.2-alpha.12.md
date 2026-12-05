# CyInsights 0.2.2 Alpha 12

**Windows x64 and Quest arm64 · ALPHA**

## Native AI tools, enabled on demand

- Integrate **CyMCPSDK 0.8.0**. Discover all 48 application functions by category and load only the schemas needed for the task.
- Enable **embedded Code Mode** by default. `cy_tools_execute` chains APIs inside the application and returns selected evidence; no Node.js, shell or JavaScript helper process is needed.
- Enable the **documentation index** by default. The AI guide and full CyDoc manual are discoverable without loading their contents at startup; registered documents are read only when requested.
- Filter results with native grep, bounded context and pagination. Subsequent pages read the retained result without executing the command again.
- Retain explicit opt-outs, builds without Code Mode, access profiles, schema validation, cancellation and private resource ownership. Optional CyInsight instrumentation shares the application's session and excludes arguments, scripts, links and results.

## Installation and updates

Windows Setup, portable edition and updater payloads are rebuilt locally as
**0.2.2-alpha.12**. Managed Alpha 11 copies can update through **Help > Updates**
with **Beta** selected. Stable continues to exclude prereleases. CyInstaller
0.1.1 uses the existing GitHub HTTPS/SHA-256 mode. Windows Authenticode signing
is not claimed. Installed profiles, portable Data and installation paths remain
under the existing updater policy.

Standard and experimental Vulkan Quest APKs carry Android version code **10**
and the existing signing certificate. This release adds no Quest profiling API.
The rebuilt English/French manual documents the new native AI capabilities.

## Verification

Builds and tests run locally, without GitHub Actions or a workflow. See
[the integration and configuration](AiIntegration.md) and
[the SDK validation report](CyMcp080Validation.md). Linux and Android checks cover
the portable gateway; the desktop interface remains Windows-only. Provider chat
verification uses local protocol fixtures, not paid-model inference.

[Downloads](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.12) ·
[Issues](https://github.com/MrMybal/CyInsights/issues)
