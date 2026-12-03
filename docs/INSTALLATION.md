# Installation — ROM-free GitHub package

Sensible World of Soccer HD Edition XBOX 360 PC-Port by edremix

Release 1.0.2 — 3 December 2026. Windows 10/11 x64 with .NET Framework 4.8 and an Xbox-compatible controller recommended. Internet access is not needed during installation. Allow at least 1 GB of free disk space for installation and working files.

1. Run **SWOS-HD-1.0.2-No-ROM-Setup.exe**.
2. Click Browse ROM and select your original, unmodified SWOS Xbox 360 World LIVE package (title ID 58410869). It commonly appears as an extensionless file inside 58410869/000D0000. The installer checks the complete SHA-256 hash and STFS block hashes before using it. Other releases are not supported.
3. Choose a **new or empty folder**. Existing installations and saves will not be overwritten. The default is under your local application-data folder.
4. Choose whether to create a desktop shortcut, then click Install. The installer integrates the game data and HD patches, verifies every resulting file, and reports success or an error. Your source ROM is never modified.
5. Start SWOS HD Launcher.exe. Read SETUP.html for display options and save migration.

The build was tested with original package SHA-256: `51bf38f8fd0f2bcc9a048f7facf761ba91906beb97aefda55c26aed3c4e2887d`.

Do not install over a development build. To update later, install into a fresh folder and reuse the per-user save location. An empty folder is replaced only after staging and verification complete; failed imports do not overwrite existing installations.
