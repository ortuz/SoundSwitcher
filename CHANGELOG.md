# Changelog

## 1.2.0

- Added Russian/English UI localization with automatic system-language detection
  and an in-app language selector (Auto, RU, EN).
- Added English documentation: `README.en.md`.
- Switched the GitHub Actions Windows build to Ninja Multi-Config, fixing the
  Visual Studio generator detection failure on hosted runners.
- Added MIT licensing information and bundled third-party notices/LGPL text.
- Updated the installer and portable package to version 1.2.0.

## 1.1.0

- Added a configurable accent palette with six presets, a custom color popup,
  24 additional shades and HEX input.
- The complete interface recolors instantly, including the title icon and
  controls.
- The standard tray icon is generated at runtime from the selected accent
  color, with an automatically chosen dark or light glyph.
- A custom tray icon still overrides the generated icon.
- The selected accent is stored in settings and restored on startup.
- Reworked the Appearance card and removed the old hint card.
- Updated the Windows installer and portable package to version 1.1.0.

## 1.0.0

- Initial release.
- Tray-based switching of the default Windows playback device.
- Ordered device list with availability checks and automatic fallback.
- Two configurable global hotkeys.
- Custom tray icon, notifications, autostart, start-minimized and
  communications device sync.
- Single-instance behavior and persistent settings.
- Portable ZIP and Inno Setup installer with uninstall support.
