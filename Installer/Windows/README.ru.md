# Windows-установщик Lintel

Установщик собран на **Inno Setup 6** и ставит браузер **per-user**, без UAC:

```
%LOCALAPPDATA%\Lintel\
  bin\ladybird.exe
  bin\ladybird-*.exe
  bin\Qt6*.dll
  bin\platforms\qwindows.dll
  share\Lagom\...
```

`bin` и `share\Lagom` — не случайность: `platform_init()` ищет ресурсы относительно каталога `bin`, а helper-процессы на Windows ищутся рядом с основным `.exe`. Не «сплющивайте» установку в один каталог.

## Что нужно

- Windows 10/11 x64;
- собранный `Build/` (Release);
- Inno Setup 6 (`ISCC.exe` в PATH, в `%LOCALAPPDATA%\Programs\Inno Setup 6` или в `Program Files (x86)\Inno Setup 6`);
- `windeployqt.exe` из Qt, использованного сборкой. Скрипт ищет его в `Build/`, но можно передать путь явно.

## Сборка установщика

Если установлен Visual Studio Build Tools с C++ и CMake/Ninja/LLVM:

```powershell
.\Installer\Windows\build-source.ps1 -Version 0.1.0
```

Скрипт сам импортирует окружение Visual Studio, вызовет `Meta\ladybird.py build`, подготовит stage и
соберёт Inno Setup. Готовый файл: `Build\packages\Lintel-0.1.0-x64-setup.exe`.

Вручную:

```powershell
# 1. Собрать браузер
py Meta\ladybird.py build --preset Release

# 2. Подготовить runtime-дерево и иконку
.\Installer\Windows\stage.ps1 `
    -BuildDir Build\release `
    -StageDir Build\windows-stage `
    -Config Release `
    -Version 0.1.0

# 3. Собрать установщик
iscc `
    /DAppVersion=0.1.0 `
    /DStageDir=Build\windows-stage `
    /DOutputDir=Build\packages `
    Installer\Windows\Lintel.iss
```

Если `windeployqt` не находится:

```powershell
.\Installer\Windows\stage.ps1 -Windeployqt C:\path\to\windeployqt.exe ...
```

`-SkipWindeployqt` оставляет установщик без Qt DLL/плагинов — только для отладки упаковки, не для релиза.

Для проверки самой упаковки без сборки исходников можно взять уже готовое runtime-дерево:

```powershell
.\Installer\Windows\stage.ps1 `
    -RuntimeDir C:\path\to\prebuilt\bin\.. `
    -MainExecutable Ladybird.exe `
    -Version 0.1.0-preview
```

В этом режиме `windeployqt` не запускается, если он не передан явно: готовый runtime уже содержит Qt.

## Что делает установщик

- Копирует staged-дерево в `%LOCALAPPDATA%\Lintel`.
- Создаёт ярлыки в меню «Пуск» и, по желанию, на рабочем столе.
- Ставит ярлыкам `System.AppUserModel.ID = Lintel.Browser` — тот же AUMID, что задаёт `main.cpp`.
- Регистрирует в `HKCU`:
  - `Software\Lintel\Capabilities` — имя, описание, иконка, `http`/`https`, `.html`/`.htm`;
  - `Software\RegisteredApplications` — запись Lintel;
  - `Software\Classes\Lintel.Browser.URL` и `Lintel.Browser.HTML` — ProgID и команды запуска.
- Добавляет необязательный пункт «Открыть параметры Windows» на финальной странице. Это единственный корректный способ предложить выбор браузера по умолчанию: `UserChoice` защищён Windows и не должен перезаписываться установщиком.
- Удаляет созданные ключи реестра при удалении.

Данные профиля (`%LOCALAPPDATA%\Lintel` → кэш, настройки, закладки) при удалении **не стираются** по умолчанию.

## Подпись

Установщик и все `.exe`/`.dll` нужно подписывать до публикации. Пример:

```powershell
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 `
    /f certificate.pfx /p $env:CERT_PASSWORD `
    Build\packages\Lintel-0.1.0-x64-setup.exe
```

Для релиза лучше EV-сертификат или Azure Trusted Signing: SmartScreen не любит новые OV-сертификаты. В Inno можно включить `SignTool` и `SignedUninstaller`, но команда подписи должна быть настроена в окружении CI.

## winget

Сгенерировать singleton-манифест:

```powershell
.\Installer\Windows\winget\New-WingetManifest.ps1 `
    -Version 0.1.0 `
    -InstallerPath Build\packages\Lintel-0.1.0-x64-setup.exe `
    -InstallerUrl https://downloads.example.org/win/Lintel-0.1.0-x64-setup.exe `
    -OutputPath Build\packages\winget\Lintel.Browser.yaml
```

Скрипт считает SHA256, подставляет URL и версию и, если `winget.exe` доступен, запускает `winget validate --manifest`. Затем манифест отправляется в `microsoft/winget-pkgs` через PR или `wingetcreate`.

`InstallerUrl` должен быть публичным HTTPS-адресом **до** отправки манифеста: winget скачивает установщик по этому URL при установке.

## CI

`.github/workflows/windows-installer.yml` собирает Windows-бинарники, вызывает `stage.ps1`, ставит Inno Setup через Chocolatey и публикует артефакт установщика. Генерация winget-манифеста включается, если при запуске workflow указан публичный `installer_url`.

## Ограничения

- Пока используется имя `ladybird.exe`; переименование в `lintel.exe` — отдельная задача брендинга.
- Нет автоматического обновления. На v1 обновления через установщик/winget; updater — следующий этап.
- Нет MSI и MSIX. Для enterprise позже добавляется WiX/MSI; MSIX требует отдельной проверки регистрации браузера по умолчанию.
- Иконка установщика генерируется из `UI/Icons/macos/app_icon.iconset/icon_256x256.png`; для релиза нужен отдельный Lintel-иконный набор.
