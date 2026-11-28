# Sound Switcher

[Русский](README.md) | [English](README.en.md)

A minimalist Windows playback-device switcher. It lives in the system tray, changes the default
output device on click and supports configurable global hotkeys.

![Sound Switcher settings](docs/screenshot-en.png)

## Features

- **Tray switching.** Left-click the tray icon to switch to the next available output device.
- **Context menu.** Right-click for the device list, **Open** and **Exit**. Clicking a device in the
  menu makes it the system default immediately.
- **Configurable order.** Add, remove and reorder devices in the settings window.
- **Availability checks.** Disabled, unplugged and missing devices are shown as unavailable and are
  skipped automatically. If the desired device disappears, the next available one is used.
- **Two global hotkeys.** Next and previous device, configurable in the settings and working from any
  application. Defaults: `Ctrl+Alt+F8` and `Ctrl+Alt+F7`.
- **Russian and English UI.** The language can be set to Auto (follow Windows), RU or EN and changes
  immediately without a restart.
- **Configurable palette.** Pick a preset accent color or enter a custom HEX color. The UI and the
  generated tray icon recolor instantly; text and glyph contrast is calculated automatically.
- **Custom tray icon.** ICO, PNG, JPG, SVG, BMP, GIF or WEBP. The file is copied into the settings
  folder, so the original can be moved or deleted. A custom icon takes priority over the generated one.
- **Quality-of-life options.** Notifications, autostart with Windows, start minimized to tray and
  optional communications-device synchronization.
- **Autosave.** Changes are applied and stored immediately; there is no Save button.
- **Single instance.** Starting the app again brings up the existing settings window.
- **Minimize to tray.** Closing or minimizing the window keeps the app running. Use the tray menu to
  exit completely.

## Requirements

- Windows 10 or Windows 11, x64.
- The installed and portable builds are self-contained: Qt libraries and the MSVC runtime are included.
- Building the installer additionally requires Inno Setup 6 on the development machine.

## Installation

1. Run `SoundSwitcher-1.2.0-setup.exe`.
2. Choose whether to install for all users (administrator rights required) or only for the current user.
3. Optionally change the install folder, create a desktop shortcut and enable autostart.
4. The wizard creates Start menu shortcuts, registers the app in **Settings → Apps → Installed apps**
   and installs a standard uninstaller.
5. Launch the app from the wizard or from the shortcut.

Uninstall via **Installed apps** or the “Uninstall Sound Switcher” Start menu shortcut. User settings
are kept in `%LOCALAPPDATA%` after uninstallation.

> The installer and executable are not code-signed, so Windows SmartScreen may warn about an unknown
> publisher when setup.exe is started for the first time.

### Portable build

If you do not want to install the app, extract `SoundSwitcher-1.2.0-win64-portable.zip` anywhere and
run `SoundSwitcher.exe`. On the first launch the settings window opens and all active output devices
are added automatically.

## Controls

| Action | Result |
| --- | --- |
| Left-click the tray icon | Switch to the next available output device |
| Right-click the tray icon | Menu: device list, Open, Exit |
| `Ctrl+Alt+F8` | Next device (default) |
| `Ctrl+Alt+F7` | Previous device (default) |
| Window close button | Hide to tray |
| Window minimize button | Hide to tray |

### Settings window

- **Current output** shows the system default device and the next device in the cycle.
- **Output devices** is an ordered list. Use the arrows to reorder, the trash button to remove, and
  **Add** to include another active device.
- **Appearance** contains the accent palette, custom HEX color and tray icon selection. The standard
  tray icon is recolored automatically; a custom icon overrides it.
- **Behavior** covers notifications, start-in-tray, autostart, communications device sync and the UI
  language.
- **Hotkeys** lets you assign both shortcuts. Click a field and press a combination. Backspace/Delete
  clears it, Esc cancels. If a shortcut is already used by another program, the old shortcut is kept
  and an error is shown.

## Data locations

```
%LOCALAPPDATA%\SoundSwitcher\Sound Switcher\settings.ini
%LOCALAPPDATA%\SoundSwitcher\Sound Switcher\sound-switcher.log
```

- Settings are stored in a plain INI file.
- The log is capped at 2 MB and rotated to `sound-switcher.log.1`.
- Custom tray icons are copied as `tray-icon.<ext>` into the same folder.
- Autostart uses
  `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, value name `SoundSwitcher`.

## Building from source

Requirements:

- Qt 6.5+ for MSVC x64 (tested with Qt 6.7.2), modules `Core`, `Gui`, `Widgets`, `Qml`, `Quick`,
  `QuickControls2`, `Network`, `Svg`.
- Visual Studio 2022 (MSVC v143) with the Windows SDK.
- CMake 3.21+.
- Inno Setup 6 only for building the installer; the portable package does not need it.

### Quick build

```powershell
$env:QT_ROOT = "C:\Qt\6.7.2\msvc2019_64"
.\scripts\build.ps1
```

The script configures CMake with the Visual Studio 2022 generator and builds a Release build into
`build\Release\`. If Qt is elsewhere:

```powershell
.\scripts\build.ps1 -QtPath "C:\Qt\6.7.2\msvc2019_64"
```

The build script also accepts `-Generator`. CI uses `Ninja Multi-Config`; run it from an MSVC
developer environment.

### Direct CMake

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH="C:\Qt\6.7.2\msvc2019_64"
cmake --build build --config Release --parallel
```

## Building the distribution

```powershell
$env:QT_ROOT = "C:\Qt\6.7.2\msvc2019_64"
.\scripts\deploy.ps1
```

The script:

1. builds the Release configuration;
2. creates `dist\SoundSwitcher-1.2.0-win64\`;
3. runs `windeployqt` to collect Qt DLLs, QML modules and the MSVC runtime;
4. creates `dist\SoundSwitcher-1.2.0-win64-portable.zip`;
5. creates `dist\SoundSwitcher-1.2.0-setup.exe` when Inno Setup is available;
6. writes SHA-256 checksums for both artifacts.

To build only the portable package, add `-SkipInstaller`. To package an existing build, use
`-SkipBuild`.

### Updating translations

The source strings are in Russian. The English translation is
`translations\soundswitcher_en.ts`, compiled to `soundswitcher_en.qm` and embedded into the app.
After changing UI strings:

```powershell
.\scripts\update-translations.ps1 -QtPath "C:\Qt\6.7.2\msvc2019_64"
```

Translate new entries in Qt Linguist, then run the script again so the `.qm` file is rebuilt.
The app follows the Windows language by default; Auto, RU and EN are also available in Settings.

## GitHub Releases and CI

Installers and portable archives are not committed to Git. They belong in **GitHub Releases**:
you can attach `.exe`, `.zip` and SHA-256 files, and the assets are public and persistent. Each asset
can be up to 2 GiB; these builds are far below that limit.

The repository contains [`.github/workflows/build.yml`](.github/workflows/build.yml):

- every push to `main`/`master` and every pull request builds the Windows x64 package and uploads
  temporary Actions artifacts;
- pushing a tag such as `v1.2.0` builds the installer and portable archive, then creates a
  GitHub Release with both files and their checksums;
- Actions artifacts require a GitHub login and expire after 14 days, while Release assets remain
  publicly available;
- the workflow uses Qt 6.7.2 (`jurplel/install-qt-action`), MSVC, Ninja Multi-Config and Inno Setup;
- the tag version must match the project version in `CMakeLists.txt`, otherwise the build stops.

First publication:

```powershell
git init
git add .
git commit -m "Initial release"
git branch -M main
git remote add origin https://github.com/<USER>/<REPO>.git
git push -u origin main

git tag v1.2.0
git push origin v1.2.0
```

Then open **Actions → Build and Release**. Successful builds attach the installers under
**Releases**. If you do not use Actions, you can upload the installer and ZIP manually.

## Testing

The repository includes `SoundSwitcherAudioProbe`, a console utility that lists active output devices
and can temporarily switch the default device and restore it:

```powershell
$env:PATH = "C:\Qt\6.7.2\msvc2019_64\bin;$env:PATH"
.\build\Release\SoundSwitcherAudioProbe.exe
.\build\Release\SoundSwitcherAudioProbe.exe --switch-test
```

A UI screenshot can be generated in the service screenshot mode:

```powershell
.\build\Release\SoundSwitcher.exe --screenshot "$PWD\ui.png"
```

## Project layout

```
src/                 C++ core
  AppController.*    state, tray, menu, settings and app logic
  AudioManager.*     Core Audio and default endpoint switching
  HotkeyManager.*    RegisterHotKey and global shortcuts
  ThemePalette.*     accent color and contrast calculations
  SettingsStore.*    QSettings and autostart
  SingleInstance.*   single-instance guard
  DeviceListModel.*  device model for QML
  TrayIconProvider.* QML image provider
qml/                 Qt Quick UI
assets/icons/        app and UI icons
resources/           qrc and Windows resources
installer/           Inno Setup script
scripts/             build, deploy and translation scripts
tests/               console audio probe
translations/        English .ts and .qm files
.github/workflows/   GitHub Actions build and release
licenses/            LGPL text for Qt
```

## Limitations

- Only the default **playback** device is changed; microphones and recording devices are unaffected.
- The app uses the undocumented Windows `IPolicyConfig` interface. It works reliably on Windows 10
  and 11, but could change in future Windows builds.
- Windows 11 can assign individual output devices to specific apps; those assignments override the
  system default.
- Notifications depend on Windows notification settings; Focus Assist can hide them.
- Reinstalling an audio driver can change endpoint IDs; re-add the device in Settings if that happens.
- The app is not a system service and does not require administrator rights to run.

## Technologies

- Qt 6.7.2 (Widgets for the native tray menu, Qt Quick/QML for the UI)
- C++20, CMake
- Windows Core Audio (`IMMDeviceEnumerator`, `IPolicyConfig`)
- Win32 `RegisterHotKey` / `WM_HOTKEY`

## License

The project source is released under the **MIT** license — see [LICENSE](LICENSE).
Third-party components and the Qt LGPLv3 terms are described in
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md); the LGPL text is in
[licenses/LGPL-3.0.txt](licenses/LGPL-3.0.txt).

If you publish a fork, replace the copyright holder in `LICENSE` as needed.
