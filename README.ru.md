# Lintel

**Lintel** — браузер для Windows, построенный на движке [Ladybird](https://ladybird.org). Это независимый форк:
он не связан с Ladybird Browser Initiative, не поддерживается и не одобряется ею.

> [!IMPORTANT]
> Lintel — ранняя alpha. Нативная сборка для Windows пока экспериментальная, сайты будут ломаться, браузер будет
> падать. Для повседневного использования он не готов.

[English version](README.md)

**Скачать:** [Lintel 0.1.0 alpha для Windows x64](https://github.com/fighxy/lintel-browser/releases/tag/v0.1.0)
— неподписанный pre-release.

## Что уже делается

Lintel сохраняет многопроцессный движок Ladybird и Qt-интерфейс для v1, а сверху добавляет продуктовую работу,
нужную Windows-браузеру:

- **Интеграция с Windows** — нативные Qt-окна, AppUserModelID, уведомления в трее и taskbar, регистрация браузера
  по умолчанию, crash-репорты с локальными minidump, ассоциации файлов и протоколов.
- **Приватность** — каталог трекеров с компаниями и категориями, allowlist для сайтов, включение и выключение
  категорий, импорт и сброс JSON-каталога, скрытие cookie-баннеров, удаление tracking-параметров, определение CNAME
  cloaking через настроенный DNS-резолвер и privacy dashboard в `about:settings`.
- **Стартовая страница** — необязательная `about:start` с плитками из закладок, поиском, fallback-иконками и пустым
  состоянием. Ею можно заменить пустую новую вкладку.
- **Windows-упаковка** — per-user установщик Inno Setup (`%LOCALAPPDATA%\Lintel`), ярлык в меню «Пуск» с AUMID
  `Lintel.Browser`, регистрация `http`/`https`/`.html`/`.htm` в `HKCU` и генератор singleton-манифеста winget.

Проектные документы:

- [Направление для Windows](Documentation/WindowsBrowserDirection.ru.md)
- [Слой приватности](Documentation/PrivacyStack.ru.md)
- [Стартовая страница](Documentation/StartPage.ru.md)
- [Брендинг](Documentation/Branding.ru.md)
- [Windows-установщик](Installer/Windows/README.ru.md)

## Статус

| Область | Состояние |
| --- | --- |
| Движок | LibWeb/LibJS из Ladybird, синхронизация с upstream |
| UI | Qt 6, оболочка v1 |
| Нативная сборка Windows | Экспериментальная, собирается в CI |
| Установщик Windows | Inno Setup, per-user; 0.1.0 alpha pre-release, без подписи; автообновления пока нет |
| winget | Генератор и валидация манифеста; публикация ещё не сделана |
| Приватность | Реализовано в исходниках; end-to-end проверка на Windows в процессе |
| Стартовая страница | Реализована; включается в настройках |
| WebExtensions | Пока не поддерживаются |
| Bitwarden / менеджер паролей | Пока не интегрирован |

## Сборка и запуск

### Windows

Нужны Visual Studio 2022 Build Tools с C++, CMake, Ninja, LLVM/clang-cl, pkg-config, zip и unzip. Затем из обычного
PowerShell:

```powershell
.\Installer\Windows\build-source.ps1 -Version 0.1.0
```

Скрипт импортирует окружение Visual Studio, собирает Lintel, готовит runtime-дерево и кладёт установщик в
`Build\packages`.

Сборка без установщика:

```powershell
py Meta\ladybird.py build --preset Release
```

Предварительные требования движка и сборка для Linux/macOS описаны в
[инструкции по сборке](Documentation/BuildInstructionsLadybird.md). Для сборки самого движка на Windows надёжнее
всего WSL2.

### CI

Workflow `Windows Installer` собирает браузер из исходников, делает Inno Setup установщик и выкладывает его
артефактом. Первая публичная сборка — [Lintel 0.1.0 alpha](https://github.com/fighxy/lintel-browser/releases/tag/v0.1.0)
— доступна как неподписанный pre-release. Подписанных релизов пока нет.

## Участие

Lintel — независимый форк. Баги движка лучше воспроизводить в upstream Ladybird; изменения движка стоит держать
upstream-friendly, а продуктовую работу — в `UI/`, `LibWebView/`, `Services/` и Windows-специфичных файлах.

В issue указывайте версию Lintel, вывод `about:version`, шаги воспроизведения и воспроизводится ли проблема в
upstream Ladybird.

## Лицензия и атрибуция

Lintel распространяется по лицензии BSD-2-Clause. В нём есть код Ladybird и других сторонних проектов; их уведомления
собраны в `LICENSES.txt` и в каталоге `licenses` установленной версии.

Ladybird — торговая марка соответствующих владельцев. Lintel — независимый форк, не связанный с проектом Ladybird
и не одобренный им.
