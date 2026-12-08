/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/Error.h>
#include <AK/NonnullOwnPtr.h>
#include <AK/Optional.h>
#include <AK/StdLibExtras.h>
#include <AK/String.h>
#include <AK/StringView.h>
#include <AK/Utf16String.h>
#include <AK/Vector.h>
#include <AK/kmalloc.h>
#include <LibWebView/NotificationAttribution.h>
#include <UI/Qt/NotificationBackendWindows.h>

#if defined(AK_OS_WINDOWS)
#    include <AK/Windows.h>
#    include <shellapi.h>
#endif

namespace Ladybird {

static void copy_utf8_to_wide(StringView text, WCHAR* destination, size_t capacity)
{
    if (!destination || capacity == 0)
        return;

    auto length = min(text.length(), capacity - 1);
    auto written = MultiByteToWideChar(CP_UTF8, 0, text.characters_without_null_termination(), static_cast<int>(length), destination, static_cast<int>(capacity - 1));
    if (written <= 0) {
        destination[0] = 0;
        return;
    }
    destination[written] = 0;
}

static void copy_utf16_to_wide(Utf16String const& text, WCHAR* destination, size_t capacity)
{
    if (!destination || capacity == 0)
        return;

    auto view = text.utf16_view();
    auto length = min(view.length_in_code_units(), capacity - 1);
    for (size_t i = 0; i < length; ++i)
        destination[i] = static_cast<WCHAR>(view.code_unit_at(i));
    destination[length] = 0;
}

struct NotificationBackendWindows::Impl {
    AK_ALLOC_WITH_KMALLOC;

    explicit Impl(NotificationBackendWindows& owner)
        : m_owner(owner)
    {
        WNDCLASSEXW window_class {};
        window_class.cbSize = sizeof(window_class);
        window_class.lpfnWndProc = window_proc;
        window_class.hInstance = GetModuleHandleW(nullptr);
        window_class.lpszClassName = WINDOW_CLASS_NAME;
        // NB: A second backend in the same process finds the class already registered, which is fine.
        RegisterClassExW(&window_class);

        // NB: A message-only window receives the notification area's callbacks without appearing to the user.
        m_window = CreateWindowExW(0, WINDOW_CLASS_NAME, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, window_class.hInstance, this);
        if (m_window)
            SetWindowLongPtrW(m_window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

        m_icon = LoadIconW(nullptr, IDI_APPLICATION);
        if (!m_icon)
            m_icon = LoadIconW(nullptr, IDI_INFORMATION);
    }

    ~Impl()
    {
        remove_tray_icon();
        if (m_window)
            DestroyWindow(m_window);
    }

    void show(WebView::PlatformNotification const& notification)
    {
        // A notification with a tag replaces the one it names. When that one is on screen, update the balloon in
        // place; the browser has already reported the old one closed.
        if (notification.replaces.has_value() && m_current_id.has_value() && *m_current_id == *notification.replaces) {
            m_current_id = notification.id;
            m_ignore_balloon_events_until = GetTickCount64() + STALE_EVENT_WINDOW_MS;
            if (!update_balloon(notification)) {
                m_current_id.clear();
                if (m_owner.on_failed)
                    m_owner.on_failed(notification.id);
                remove_tray_icon_if_idle();
                show_next();
                return;
            }
            if (m_owner.on_shown)
                m_owner.on_shown(notification.id);
            return;
        }

        if (notification.replaces.has_value())
            m_pending.remove_all_matching([&](auto const& pending) { return pending.id == *notification.replaces; });

        // The notification area has one balloon at a time. Keep the rest until the visible one goes away.
        if (m_current_id.has_value()) {
            m_pending.append(notification);
            return;
        }

        show_now(notification);
    }

    void close(u64 id)
    {
        if (m_current_id.has_value() && *m_current_id == id) {
            m_current_id.clear();
            hide_balloon();
            m_ignore_balloon_events_until = GetTickCount64() + STALE_EVENT_WINDOW_MS;
            if (m_owner.on_closed)
                m_owner.on_closed(id, WebView::NotificationBackend::ByUser::No);
            remove_tray_icon_if_idle();
            show_next();
            return;
        }

        auto removed = m_pending.remove_all_matching([&](auto const& pending) { return pending.id == id; });
        if (removed && m_owner.on_closed)
            m_owner.on_closed(id, WebView::NotificationBackend::ByUser::No);
    }

private:
    static constexpr wchar_t const* WINDOW_CLASS_NAME = L"LintelNotificationBackendWindow";
    static constexpr UINT TRAY_ICON_ID = 1;
    static constexpr UINT NOTIFICATION_MESSAGE = WM_APP + 0x4E;
    static constexpr u64 STALE_EVENT_WINDOW_MS = 250;
    static constexpr size_t TIP_CAPACITY = 128;
    static constexpr size_t INFO_TITLE_CAPACITY = 64;
    static constexpr size_t INFO_CAPACITY = 256;

    static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
    {
        auto* impl = reinterpret_cast<Impl*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (impl && message == NOTIFICATION_MESSAGE) {
            impl->handle_tray_event(lparam);
            return 0;
        }
        return DefWindowProcW(window, message, wparam, lparam);
    }

    void handle_tray_event(LPARAM event)
    {
        if (!m_current_id.has_value())
            return;

        switch (static_cast<UINT>(event)) {
        case NIN_BALLOONUSERCLICK: {
            auto id = *m_current_id;
            m_current_id.clear();
            m_ignore_balloon_events_until = GetTickCount64() + STALE_EVENT_WINDOW_MS;
            if (m_owner.on_clicked)
                m_owner.on_clicked(id);
            if (m_owner.on_closed)
                m_owner.on_closed(id, WebView::NotificationBackend::ByUser::Yes);
            remove_tray_icon_if_idle();
            show_next();
            break;
        }
        case NIN_BALLOONHIDE:
            if (GetTickCount64() >= m_ignore_balloon_events_until)
                finish_current(WebView::NotificationBackend::ByUser::Yes);
            break;
        case NIN_BALLOONTIMEOUT:
            if (GetTickCount64() >= m_ignore_balloon_events_until)
                finish_current(WebView::NotificationBackend::ByUser::No);
            break;
        default:
            break;
        }
    }

    void finish_current(WebView::NotificationBackend::ByUser by_user)
    {
        if (!m_current_id.has_value())
            return;

        auto id = *m_current_id;
        m_current_id.clear();
        m_ignore_balloon_events_until = GetTickCount64() + STALE_EVENT_WINDOW_MS;
        if (m_owner.on_closed)
            m_owner.on_closed(id, by_user);
        remove_tray_icon_if_idle();
        show_next();
    }

    void show_next()
    {
        if (m_current_id.has_value() || m_pending.is_empty())
            return;
        auto notification = m_pending.take_first();
        show_now(notification);
    }

    void show_now(WebView::PlatformNotification const& notification)
    {
        if (!ensure_tray_icon()) {
            if (m_owner.on_failed)
                m_owner.on_failed(notification.id);
            return;
        }

        if (!update_balloon(notification)) {
            if (m_owner.on_failed)
                m_owner.on_failed(notification.id);
            remove_tray_icon_if_idle();
            return;
        }

        m_current_id = notification.id;
        if (m_owner.on_shown)
            m_owner.on_shown(notification.id);
    }

    bool ensure_tray_icon()
    {
        if (m_tray_icon_added)
            return true;
        if (!m_window)
            return false;

        auto data = base_data();
        data.uFlags = NIF_MESSAGE | NIF_TIP;
        if (m_icon)
            data.uFlags |= NIF_ICON;
        if (!Shell_NotifyIconW(NIM_ADD, &data))
            return false;

        m_tray_icon_added = true;
        return true;
    }

    void remove_tray_icon()
    {
        if (!m_tray_icon_added)
            return;
        auto data = base_data();
        Shell_NotifyIconW(NIM_DELETE, &data);
        m_tray_icon_added = false;
    }

    void remove_tray_icon_if_idle()
    {
        if (!m_current_id.has_value() && m_pending.is_empty())
            remove_tray_icon();
    }

    bool update_balloon(WebView::PlatformNotification const& notification)
    {
        // FIXME: Show the page's icon once a Gfx::Bitmap can become an HICON without a detour through Qt.
        auto data = base_data();
        data.uFlags = NIF_MESSAGE | NIF_TIP | NIF_INFO;
        if (m_icon)
            data.uFlags |= NIF_ICON;
        data.dwInfoFlags = NIIF_INFO;
        if (notification.data.silent.value_or(false))
            data.dwInfoFlags |= NIIF_NOSOUND;
        // A replacement without renotify should update the balloon without alerting again.
        if (notification.replaces.has_value() && !notification.data.renotify)
            data.dwInfoFlags |= NIIF_NOSOUND;
        if (notification.data.require_interaction)
            data.uTimeout = 30000;

        auto title_text = WebView::platform_text(notification.data.title);
        if (title_text.is_empty())
            title_text = MUST(String::from_utf8("Lintel"sv));

        auto body_text = WebView::platform_text(notification.data.body);
        if (!notification.attribution.is_empty()) {
            if (body_text.is_empty())
                body_text = notification.attribution;
            else
                body_text = MUST(String::formatted("{}\n{}", body_text, notification.attribution));
        }
        if (body_text.is_empty())
            body_text = title_text;

        auto title = Utf16String::from_utf8(title_text);
        auto body = Utf16String::from_utf8(body_text);
        copy_utf16_to_wide(title, data.szInfoTitle, INFO_TITLE_CAPACITY);
        copy_utf16_to_wide(body, data.szInfo, INFO_CAPACITY);

        return Shell_NotifyIconW(NIM_MODIFY, &data);
    }

    void hide_balloon()
    {
        auto data = base_data();
        data.uFlags = NIF_INFO;
        data.szInfo[0] = 0;
        data.szInfoTitle[0] = 0;
        Shell_NotifyIconW(NIM_MODIFY, &data);
    }

    NOTIFYICONDATAW base_data() const
    {
        NOTIFYICONDATAW data {};
        data.cbSize = sizeof(data);
        data.hWnd = m_window;
        data.uID = TRAY_ICON_ID;
        data.uCallbackMessage = NOTIFICATION_MESSAGE;
        data.hIcon = m_icon;
        copy_utf8_to_wide("Lintel"sv, data.szTip, TIP_CAPACITY);
        return data;
    }

    NotificationBackendWindows& m_owner;
    HWND m_window { nullptr };
    HICON m_icon { nullptr };
    bool m_tray_icon_added { false };
    Optional<u64> m_current_id;
    Vector<WebView::PlatformNotification> m_pending;
    u64 m_ignore_balloon_events_until { 0 };
};

NotificationBackendWindows::NotificationBackendWindows()
    : m_impl(make<Impl>(*this))
{
}

NotificationBackendWindows::~NotificationBackendWindows() = default;

void NotificationBackendWindows::show(WebView::PlatformNotification const& notification)
{
    m_impl->show(notification);
}

void NotificationBackendWindows::close(u64 id)
{
    m_impl->close(id);
}

}
