/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <LibWebView/Forward.h>
#include <UI/Qt/BookmarkStore.h>
#include <UI/Qt/WebUIPage.h>

namespace Ladybird {

// The optional start page: the user's favorite sites as tiles, taken from their bookmarks. It is an ordinary bookmark
// observer, so a bookmark added in another tab shows up the next time the page is opened, and a page that is already
// open follows the store as it changes.
class StartPage final
    : public WebUIPage
    , public BookmarkStoreObserver {
public:
    explicit StartPage(u64 web_ui_id);

    virtual void received_message(String const& name, JsonValue const&) override;

private:
    virtual void bookmarks_changed() override;

    void load_start_page();
};

}
