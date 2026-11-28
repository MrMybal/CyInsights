# Windows packaging moved to CyInstaller

The NSIS compiler, script and app-specific updater were retired. Use the
[CyInstaller packaging and migration guide](../CyInstaller/README.md).
Existing NSIS users install the first trusted offline Setup into a distinct empty
folder. Their profile stays in place; no automatic legacy uninstall/move occurs.
