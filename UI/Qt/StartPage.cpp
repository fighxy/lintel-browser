/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/JsonObject.h>
#include <LibURL/InternalURLs.h>
#include <UI/Qt/Application.h>
#include <UI/Qt/StartPage.h>

namespace Ladybird {

StartPage::StartPage(u64 web_ui_id)
    : WebUIPage(web_ui_id)
    , BookmarkStoreObserver(Application::bookmark_store())
{
}

void StartPage::received_message(String const& name, JsonValue const&)
{
    if (name == "loadStartPage"sv)
        load_start_page();
    else
        warnln("Received message from about:start for unrecognized interface: {}", name);
}

void StartPage::bookmarks_changed()
{
    load_start_page();
}

void StartPage::load_start_page()
{
    auto& store = Application::bookmark_store();
    auto items = store.serialize_items([&](String const& favicon_hash) {
        return store.favicon_png(favicon_hash);
    });

    JsonObject data;
    data.set("items"sv, move(items));
    data.set("bookmarksUrl"sv, URL::about_bookmarks().serialize());

    if (auto const& engine = Application::settings().search_engine_settings().engine; engine.has_value()) {
        data.set("searchName"sv, engine->name);
        data.set("searchUrl"sv, engine->query_url);
    }

    send_message("loadStartPage"_string, move(data));
}

}
