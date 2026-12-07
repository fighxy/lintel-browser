/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Optional.h>
#include <AK/String.h>
#include <AK/StringView.h>
#include <AK/Types.h>
#include <AK/Vector.h>
#include <LibWebCommon/TrackerCatalog.h>

namespace WebView {

enum class ContentBlockingState : u8 {
    Unavailable,
    Disabled,
    SiteDisabled,
    Enabled,
    NoRules,
};

// A resource the content blocker knows about, named by its host and what kind of resource it was, such as a script or an
// image. A host in the tracker catalog also carries the company and category the catalog knows.
struct BlockedResource {
    String host;
    String kind;
    String company;
    TrackerCategory category { TrackerCategory::Other };
    bool blocked { true };

    bool is_tracker() const { return category != TrackerCategory::Other; }
};

struct ContentBlockingSnapshot {
    Optional<String> site;
    ContentBlockingState state { ContentBlockingState::Unavailable };
    Vector<BlockedResource> blocked_resources;
    // Every tracker the page requested, whether or not the blocker stopped it.
    Vector<BlockedResource> trackers;

    bool enabled() const { return state == ContentBlockingState::Enabled || state == ContentBlockingState::NoRules; }
    bool can_toggle() const { return site.has_value() && (enabled() || state == ContentBlockingState::SiteDisabled); }
};

}
