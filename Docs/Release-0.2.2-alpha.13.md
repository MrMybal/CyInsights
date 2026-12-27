# CyInsights 0.2.2 Alpha 13

**Windows x64 and Quest arm64 · ALPHA** · [Français](https://github.com/MrMybal/CyInsights/blob/v0.2.2-alpha.13/Docs/Release-0.2.2-alpha.13.fr.md)

## Remote recordings

A temporarily unresponsive game no longer interrupts trace reception. If the game
pauses at a breakpoint, resume it and watch the byte count in **Session**.
CyInsights shows how long it has been waiting. A prolonged loss of contact can
still leave a partial trace.

If Quest tile retrieval fails during finalization, open the saved `.cycapture`.
The native trace remains available. **Session > Recorded sources** shows why
`quest.ovr.tiles` is unavailable.

## Desktop and automation

- Closing a capture frees its temporary cache. After an interrupted session, the next launch removes abandoned caches and leaves other running instances alone.
- The desktop uses **CyUI 1.3.0**. CyInsights tries to restore rendering after a graphics device loss and reports view errors while keeping captures open.
- The JSON reader rejects input nested more than 256 containers deep.
- **Script change** — Omit `meta_gpu.adb_path` in `capture_start` or leave it empty. A nonempty path returns `InvalidParameters`. Select ADB in the desktop capture options or use automatic detection.

## Install or update

- **From Alpha 12 on Windows**, finish active captures and analyses, then open **Help > Updates**, select **Beta** and choose **Update**. The installation folder and profile stay in place. Portable copies keep their own `Data/`. Stable excludes this prerelease.
- **First installation** — Download the [offline Setup](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-setup.exe) or extract the [complete portable ZIP](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-0.2.2-alpha.13-win-x64-portable.zip). CyInstaller 0.1.1 uses GitHub HTTPS and SHA-256. Windows binaries are not Authenticode-signed.
- **Quest** — Install the [Standard](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Standard-arm64.apk) or [experimental Vulkan](https://github.com/MrMybal/CyInsights/releases/download/v0.2.2-alpha.13/CyInsights-v0.2.2-alpha.13-Quest-Vulkan-arm64.apk) APK over the matching variant. Both use version code **11** and the existing certificate. The headset updater offers stable releases only.
- **Unreal projects** — Rebuild the updated plugin sources with your licensed engine to pick up the game-side changes. Remote recording tests use a simulated game. Headset behavior still needs hardware validation.

[All downloads](https://github.com/MrMybal/CyInsights/releases/tag/v0.2.2-alpha.13) · [Update and migration guide](https://github.com/MrMybal/CyInsights/blob/v0.2.2-alpha.13/Docs/Updates.md) · [Report an issue](https://github.com/MrMybal/CyInsights/issues)
