# Приватность Lintel: трекеры, cookie-баннеры, CNAME и дашборд

Документ описывает встроенный слой приватности Lintel Browser: что именно блокируется, где это
реализовано и какие ограничения стоит знать до релиза. Все механизмы работают без расширений и
не зависят от Ghostery.

## Слои защиты

### 1. Каталог трекеров (компания + категория)

Встроенный каталог хранит домены, сгруппированные по компании и категории:

- `Advertising`
- `Analytics`
- `Social`
- `Content`
- `Fingerprinting`
- `Consent`
- `Other`

Каталог лежит в `LibWebCommon` и может быть заменён пользовательским JSON:

```json
{
  "version": "2026.12.1",
  "entries": [
    { "domain": "doubleclick.net", "company": "Google", "category": "advertising" }
  ]
}
```

Совпадение идёт по границе метки: `stats.g.doubleclick.net` наследует запись `doubleclick.net`.
Пользовательские категории включаются и выключаются в `about:settings`, импорт и сброс каталога
делаются там же.

### 2. Блокировка по категориям

Категория применяется к **сторонним** хостам из каталога. Собственные запросы сайта не блокируются
по каталогу, даже если домен сайта в него попал: это оставляет место для списков фильтров и не ломает
сайт. Для страницы, добавленной в allowlist, категории не действуют.

### 3. Списки фильтров и косметика

Обычные EasyList/EasyPrivacy-подобные списки продолжают работать как раньше: сетевые правила,
косметические правила, пользовательские подписки и локальные файлы. Встроенный каталог — дополнение к
ним, а не замена.

### 4. Скрытие cookie-баннеров

Встроенный CSS скрывает популярные consent-фреймворки:

- OneTrust
- Cookiebot
- Didomi
- Usercentrics
- TrustArc
- Quantcast Choice
- Sourcepoint
- iubenda
- Cookie Law Info
- Osano / CookieConsent
- Funding Choices

CSS добавляется в `Document::content_blocker_style_sheet()` и не зависит от списков фильтров.
Дополнительно снимается `overflow: hidden` у `html`/`body`, если баннер занимал весь экран.
Механизм эвристический: незнакомые самописные баннеры могут остаться.

### 5. Удаление tracking-параметров

При top-level переходе из адресной строки удаляются параметры вида:

- `utm_*`, `gclid`, `fbclid`, `msclkid`, `ttclid`, `twclid`, `yclid`, `wbraid`, `gbraid`
- партнёрские метки (`mc_cid`, `mkt_tok`, `vero_conv`, `hsa_*`, `mtm_*` и т. п.)

Удаление выполняется в `CanonicalNavigable::begin_navigation()` до создания записи истории, поэтому
очищенный URL попадает и в историю, и в сеть. Подресурсы и редиректы не переписываются.

### 6. CNAME cloaking

CNAME-трекер — это first-party имя сайта (например, `metrics.example.com`), которое через DNS является
алиасом трекерского домена. Каталог такое имя не видит, поэтому Lintel:

1. для first-party подресурсов (HTTP/HTTPS/WS/WSS) запрашивает CNAME через `RequestServer`;
2. если цель есть в каталоге, запоминает пару «хост → цель» в `TrackerCatalog`;
3. относит хост к компании и категории цели;
4. блокирует последующие запросы к этому хосту, если категория включена.

Запрос идёт через `DNS::Resolver` из `LibDNS`, то есть учитывает выбранный DNS-сервер, DNS-over-TLS и
DNSSEC-настройки. При настроенном прокси, который сам резолвит имена, проверка пропускается: ответ
системного DNS не описывал бы реальное соединение.

## Privacy dashboard

В `about:settings` на вкладке **Privacy and security** есть карточка **Privacy dashboard**:

- Trackers detected
- Trackers blocked
- Tracking parameters removed
- CNAME-cloaked trackers
- Cookie banners (включено/выключено)
- Top companies / Top categories / Top sites
- Reset statistics

Счётчики живут в памяти процесса UI до перезапуска браузера. Они обновляются, пока открыта вкладка
настроек, и сбрасываются кнопкой.

## Модель данных

`LibWebView/PrivacyStats` — потокобезопасный счётчик:

```cpp
PrivacyStats::the().record_tracker(site, company, category, blocked);
PrivacyStats::the().record_cname(site, host, company, category, blocked);
PrivacyStats::the().record_tracking_parameters_stripped(count);
```

`SettingsUI::serialize_settings()` добавляет в JSON настроек объект `privacyStats`, а `blocking.js`
рисует карточки. Это позволяет позже вынести статистику в отдельную страницу без изменения формата.

## Ограничения

- Статистика только за сессию, без истории по дням и без экспорта.
- CNAME-блокировка не отменяет уже начатый запрос: первый запрос проходит, последующие блокируются.
- CNAME-проверка выполняется только для first-party хостов; сторонние хосты и так видны каталогу.
- Таблица проверенных хостов живёт в процессе WebContent; после перезапуска проверка выполняется снова.
- Скрытие баннеров — CSS-эвристика, а не универсальный consent API.
- Tracking-параметры удаляются только на top-level навигации.
- Список категорий и каталог не являются юридически выверенной базой; перед релизом нужна проверка
  лицензий источников данных.

## Карта файлов

| Компонент | Файлы |
| --- | --- |
| Каталог трекеров, CNAME-кэш | `Libraries/LibWebCommon/TrackerCatalog.h/.cpp` |
| Tracking-параметры | `Libraries/LibWebCommon/TrackingParameters.h/.cpp` |
| CSS cookie-баннеров | `Libraries/LibWebCommon/Privacy/CookieBannerHiding.h` |
| Политика страницы | `Libraries/LibWeb/Page/Page.h/.cpp` |
| Детект и блокировка запросов | `Libraries/LibWeb/Loader/ResourceLoader.cpp` |
| Внедрение CSS | `Libraries/LibWeb/DOM/Document.cpp` |
| Статистика | `Libraries/LibWebView/PrivacyStats.h/.cpp` |
| Настройки | `Libraries/LibWebView/Settings.h/.cpp` |
| Политика и каталог в UI | `Libraries/LibWebView/Application.cpp` |
| Снимок для toolbar | `Libraries/LibWebView/ViewImplementation.cpp` |
| CNAME в RequestServer | `Services/RequestServer/ConnectionFromClient.cpp` (`resolve_cname`) |
| Настройки: HTML/JS | `Base/res/ladybird/about-pages/settings.html`, `settings/blocking.js` |

## Что проверить при первой сборке

1. Запрос CNAME через `DNS::Resolver` и разбор `LookupResult::Record::text`.
2. IPC-сообщения `set_content_blocking_policy` и `did_detect_cname` на обеих сторонах.
3. Появление записей в дашборде после загрузки страницы с известным трекером.
4. Сброс статистики без перезагрузки страницы настроек.
5. Отсутствие ложных блокировок собственных скриптов сайта при включённых категориях.
6. Скрытие OneTrust/Cookiebot на тестовой странице и отсутствие «прыжков» layout.
