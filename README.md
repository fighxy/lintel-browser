# Lintel

**Lintel** is a Windows-first web browser built on the [Ladybird](https://ladybird.org) engine. It is an independent
fork: not affiliated with, endorsed by, or supported by the Ladybird Browser Initiative.

> [!IMPORTANT]
> Lintel is early alpha software. The native Windows build is still experimental, websites will break, and the
> browser will crash sometimes. Do not use it as a daily driver yet.

[Русская версия](README.ru.md)

**Download:** [Lintel 0.1.0 alpha for Windows x64](https://github.com/fighxy/lintel-browser/releases/tag/v0.1.0)
— unsigned pre-release.

## What is being built

Lintel keeps Ladybird's multi-process engine and Qt UI for v1, and adds the product work needed for a Windows-first
browser:

- **Windows integration** — native Qt windowing, AppUserModelID, taskbar and tray notifications, default-browser
  registration, crash reporting with local minidumps, and Windows file/protocol associations.
- **Privacy** — a tracker catalog with companies and categories, per-site allowlist, enable/disable by category,
  JSON catalog import/reset, cookie-banner hiding, tracking-parameter stripping, CNAME-cloaking detection through the
  configured DNS resolver, and a privacy dashboard in `about:settings`.
- **Start page** — optional `about:start` with tiles made from bookmarks, a search field, favicon fallbacks, and an
  empty state. It can replace the blank new tab page.
- **Windows packaging** — an Inno Setup per-user installer (`%LOCALAPPDATA%\Lintel`), Start Menu shortcut with
  `Lintel.Browser` AUMID, per-user `http`/`https`/`.html`/`.htm` registration, and a singleton winget manifest
  generator.

The source tree also contains the long-term direction and design notes:

- [Windows direction](Documentation/WindowsBrowserDirection.ru.md)
- [Privacy stack](Documentation/PrivacyStack.ru.md)
- [Start page](Documentation/StartPage.ru.md)
- [Branding](Documentation/Branding.ru.md)
- [Windows installer](Installer/Windows/README.ru.md)

## Status

| Area | State |
| --- | --- |
| Engine | Ladybird LibWeb/LibJS, tracked against upstream |
| UI | Qt 6, v1 shell |
| Native Windows build | Experimental, built in CI |
| Windows installer | Inno Setup, per-user; 0.1.0 alpha pre-release, unsigned; auto-update is not done yet |
| winget | Manifest generator and validation; publication pending |
| Privacy features | Implemented in source; end-to-end Windows verification in progress |
| Start page | Implemented in source; enabled per user in Settings |
| WebExtensions | Not supported yet |
| Bitwarden / password manager | Not integrated yet |

## Build and run

### Windows

Install Visual Studio 2022 Build Tools with the C++ workload, CMake, Ninja, LLVM/clang-cl, pkg-config, zip and unzip.
Then, from a normal PowerShell:

```powershell
.\Installer\Windows\build-source.ps1 -Version 0.1.0
```

The script imports the Visual Studio environment, builds Lintel, stages the runtime tree and produces the installer in
`Build\packages`.

To build without the installer:

```powershell
py Meta\ladybird.py build --preset Release
```

See [the build instructions](Documentation/BuildInstructionsLadybird.md) for the engine prerequisites and the Linux
and macOS build paths inherited from Ladybird. WSL2 remains the most reliable way to build the engine on Windows.

### CI

The `Windows Installer` workflow builds the browser from source, produces the Inno Setup installer and uploads it as a
workflow artifact. The first public build, [Lintel 0.1.0 alpha](https://github.com/fighxy/lintel-browser/releases/tag/v0.1.0),
is available as an unsigned pre-release. Signed releases are not available yet.

## Contributing

Lintel is an independent fork and does not accept Ladybird Bugzilla/Discord reports as Lintel reports. Keep engine
changes upstream-friendly where possible and put product work in `UI/`, `LibWebView/`, `Services/` and the Windows
specific platform files.

Before opening an issue, include the Lintel version, `about:version` output, reproduction steps and whether the issue
also reproduces in upstream Ladybird.

## License and attribution

Lintel is distributed under the BSD-2-Clause license. It contains code from Ladybird and other third-party projects;
their notices are collected in `LICENSES.txt` and the installed `licenses` directory.

Ladybird is a trademark of its respective owners. Lintel is an independent fork and is not affiliated with or endorsed
by the Ladybird project.
