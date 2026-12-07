/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/Error.h>
#include <AK/String.h>
#include <LibWebView/DefaultBrowser.h>
#include <UI/Qt/DefaultBrowserWindows.h>

#include <QCoreApplication>
#include <QDir>
#include <QString>

#if defined(AK_OS_WINDOWS)
#    include <AK/Windows.h>
#    include <shellapi.h>
#    include <winreg.h>
#endif

#include <cwchar>

namespace Ladybird {

using WebView::DefaultBrowserStatus;
using WebView::MakeDefaultBrowserResult;

namespace {

enum class SchemeProbe {
    Missing,
    Ours,
    Other,
    Error,
};

bool set_registry_string(wchar_t const* subkey, wchar_t const* value_name, wchar_t const* value)
{
    HKEY key = nullptr;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, subkey, 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return false;

    auto bytes = static_cast<DWORD>((wcslen(value) + 1) * sizeof(wchar_t));
    auto result = RegSetValueExW(key, value_name, 0, REG_SZ, reinterpret_cast<BYTE const*>(value), bytes);
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}

SchemeProbe query_scheme(wchar_t const* scheme)
{
    wchar_t subkey[256];
    auto written = std::swprintf(subkey, sizeof(subkey) / sizeof(subkey[0]),
        L"Software\\Microsoft\\Windows\\Shell\\Associations\\UrlAssociations\\%s\\UserChoice", scheme);
    if (written < 0)
        return SchemeProbe::Error;

    wchar_t value[128];
    DWORD value_size = sizeof(value);
    auto result = RegGetValueW(HKEY_CURRENT_USER, subkey, L"ProgId", RRF_RT_REG_SZ, nullptr, value, &value_size);
    if (result == ERROR_FILE_NOT_FOUND || result == ERROR_PATH_NOT_FOUND)
        return SchemeProbe::Missing;
    if (result != ERROR_SUCCESS)
        return SchemeProbe::Error;

    return wcscmp(value, L"Lintel.Browser.URL") == 0 ? SchemeProbe::Ours : SchemeProbe::Other;
}

}

DefaultBrowserWindows::DefaultBrowserWindows() = default;

DefaultBrowserWindows::~DefaultBrowserWindows() = default;

void DefaultBrowserWindows::refresh()
{
    auto http = query_scheme(L"http");
    auto https = query_scheme(L"https");

    if (http == SchemeProbe::Error || https == SchemeProbe::Error) {
        did_read_status(DefaultBrowserStatus::Unavailable);
        return;
    }

    auto is_default = http == SchemeProbe::Ours && https == SchemeProbe::Ours;
    did_read_status(is_default ? DefaultBrowserStatus::Default : DefaultBrowserStatus::NotDefault);
}

void DefaultBrowserWindows::make_default(Function<void(MakeDefaultBrowserResult const&)> on_complete)
{
    MakeDefaultBrowserResult result;

    if (!ensure_registered()) {
        result.failed = true;
        result.system_message = MUST(String::from_utf8("Lintel could not register itself in Windows Settings."sv));
        on_complete(result);
        return;
    }

    auto shell_result = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", L"ms-settings:defaultapps", nullptr, nullptr, SW_SHOWNORMAL));
    if (shell_result <= 32) {
        result.failed = true;
        result.system_message = MUST(String::formatted("Windows Settings could not be opened (error {}).", static_cast<int>(shell_result)));
        on_complete(result);
        return;
    }

    // Windows only lets the user choose the default browser. Opening the page is as far as an application can go;
    // the status refreshes when the browser comes back into focus.
    result.failed = true;
    on_complete(result);
}

bool DefaultBrowserWindows::ensure_registered()
{
    auto executable = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
    if (executable.isEmpty())
        return false;

    auto icon = executable + QStringLiteral(",0");
    auto command = QStringLiteral("\"") + executable + QStringLiteral("\" \"%1\"");

    auto icon_wide = reinterpret_cast<wchar_t const*>(icon.utf16());
    auto command_wide = reinterpret_cast<wchar_t const*>(command.utf16());

    bool registered = true;

    // The ProgIDs that Settings assigns to links and HTML files.
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.URL", nullptr, L"Lintel URL");
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.URL", L"URL Protocol", L"");
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.URL", L"FriendlyTypeName", L"Lintel URL");
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.URL", L"DefaultIcon", icon_wide);
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.URL\\shell\\open\\command", nullptr, command_wide);

    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.HTML", nullptr, L"Lintel HTML Document");
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.HTML", L"FriendlyTypeName", L"Lintel HTML Document");
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.HTML", L"DefaultIcon", icon_wide);
    registered &= set_registry_string(L"Software\\Classes\\Lintel.Browser.HTML\\shell\\open\\command", nullptr, command_wide);

    // What Settings lists under Default apps.
    registered &= set_registry_string(L"Software\\Lintel\\Capabilities", L"ApplicationName", L"Lintel");
    registered &= set_registry_string(L"Software\\Lintel\\Capabilities", L"ApplicationDescription", L"Lintel Browser");
    registered &= set_registry_string(L"Software\\Lintel\\Capabilities", L"ApplicationIcon", icon_wide);
    registered &= set_registry_string(L"Software\\Lintel\\Capabilities\\URLAssociations", L"http", L"Lintel.Browser.URL");
    registered &= set_registry_string(L"Software\\Lintel\\Capabilities\\URLAssociations", L"https", L"Lintel.Browser.URL");
    registered &= set_registry_string(L"Software\\Lintel\\Capabilities\\FileAssociations", L".html", L"Lintel.Browser.HTML");
    registered &= set_registry_string(L"Software\\Lintel\\Capabilities\\FileAssociations", L".htm", L"Lintel.Browser.HTML");
    registered &= set_registry_string(L"Software\\RegisteredApplications", L"Lintel", L"Software\\Lintel\\Capabilities");

    return registered;
}

}
