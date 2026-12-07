/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/NonnullOwnPtr.h>
#include <LibWebView/NotificationBackend.h>

namespace Ladybird {

// Shows notifications through the Windows notification area. A balloon does not need the application to be packaged or
// registered with an AppUserModelID, which makes it the backend that works before the installer exists.
class NotificationBackendWindows final : public WebView::NotificationBackend {
public:
    NotificationBackendWindows();
    virtual ~NotificationBackendWindows() override;

    virtual void show(WebView::PlatformNotification const&) override;
    virtual void close(u64) override;

private:
    struct Impl;
    NonnullOwnPtr<Impl> m_impl;
};

}
