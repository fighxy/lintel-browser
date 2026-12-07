/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWebView/DefaultBrowser.h>

namespace Ladybird {

// Windows does not let an application make itself the default browser. This backend registers the browser as a
// candidate in Settings > Default apps, reports whether it is the default, and opens that page when asked to change it.
class DefaultBrowserWindows final : public WebView::DefaultBrowser {
public:
    DefaultBrowserWindows();
    virtual ~DefaultBrowserWindows() override;

    virtual void refresh() override;
    virtual void make_default(Function<void(WebView::MakeDefaultBrowserResult const&)> on_complete) override;

private:
    bool ensure_registered();
};

}
