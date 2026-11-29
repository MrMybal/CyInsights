# CyInsights 0.2.2 Alpha 9

Packaging correction (29 November 2026): the default folder and shortcuts use **CyInsights**, without an installer suffix. Custom destinations remain available. Version and application binaries are unchanged; existing installations are not moved. See [migration](Updates.md).

**Windows x64 and Quest arm64 · ALPHA**

Windows installation and updates now use the official CyInstaller engine at
revision `410d520`, explicitly in GitHub mode: HTTPS and SHA-256, without an
Ed25519 publisher signature. Both installed and complete portable distributions
include their own updater. Portable Data remains local after moving, updating
or rolling back a copy. Settings and recordings are preserved.

The native assistant/CLI/MCP uses CyMCPSDK 0.7.5. The illustrated CyDoc 0.2.0
manual provides complete English/French tutorials, learning paths, troubleshooting
and corrected diagrams while retaining existing addresses.

## Downloads and migration

Use the offline Setup EXE or complete `*-win-x64-portable.zip`. The portable
payload is an updater asset, not a first-install archive. SDK and Unreal plugin
sources are separate downloads. Standard/Vulkan Quest APKs are rebuilt with an
increased Android version code and the existing certificate.

Published versions through Alpha 7 need a manual first relay. Use a fresh empty
Setup destination or a separate portable extraction, preserving the installed
profile or explicitly backed-up Data. A local Alpha 8 or another Ed25519/root
installation refuses an ordinary downgrade to GitHub mode. Back up its profile,
uninstall with its trusted engine while keeping user data, then install the new
Setup and verify the profile. Keep its trusted recovery package. See [migration](Updates.md).

## Alpha limits

Windows binaries do not claim Authenticode signing. GitHub mode relies on the
configured repository and public HTTPS assets, rather than a publisher signature.
No Linux desktop package exists. Quest detailed overlays remain experimental
and require a supported prepared Development Vulkan target. Full native logs,
memory callstack browsing and unavailable capture sources retain their limits.
Real Quest device behavior requires device validation. See the
[issue tracker](https://github.com/MrMybal/CyInsights/issues).
