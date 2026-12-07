/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/Array.h>
#include <AK/Error.h>
#include <AK/JsonValue.h>
#include <AK/Optional.h>
#include <AK/String.h>
#include <AK/StringView.h>
#include <AK/Types.h>
#include <LibWebCommon/Export.h>

namespace WebView {

enum class TrackerCategory : u8 {
    Advertising,
    Analytics,
    Social,
    Content,
    Fingerprinting,
    Consent,
    Other,
};

inline constexpr Array<TrackerCategory, 7> TRACKER_CATEGORIES {
    TrackerCategory::Advertising,
    TrackerCategory::Analytics,
    TrackerCategory::Social,
    TrackerCategory::Content,
    TrackerCategory::Fingerprinting,
    TrackerCategory::Consent,
    TrackerCategory::Other,
};

constexpr StringView tracker_category_name(TrackerCategory category)
{
    switch (category) {
    case TrackerCategory::Advertising:
        return "Advertising"sv;
    case TrackerCategory::Analytics:
        return "Analytics"sv;
    case TrackerCategory::Social:
        return "Social"sv;
    case TrackerCategory::Content:
        return "Content"sv;
    case TrackerCategory::Fingerprinting:
        return "Fingerprinting"sv;
    case TrackerCategory::Consent:
        return "Consent"sv;
    case TrackerCategory::Other:
        return "Other"sv;
    }
    return "Other"sv;
}

constexpr StringView tracker_category_setting_name(TrackerCategory category)
{
    switch (category) {
    case TrackerCategory::Advertising:
        return "advertising"sv;
    case TrackerCategory::Analytics:
        return "analytics"sv;
    case TrackerCategory::Social:
        return "social"sv;
    case TrackerCategory::Content:
        return "content"sv;
    case TrackerCategory::Fingerprinting:
        return "fingerprinting"sv;
    case TrackerCategory::Consent:
        return "consent"sv;
    case TrackerCategory::Other:
        return "other"sv;
    }
    return "other"sv;
}

constexpr StringView tracker_category_description(TrackerCategory category)
{
    switch (category) {
    case TrackerCategory::Advertising:
        return "Ads, retargeting, and conversion pixels."sv;
    case TrackerCategory::Analytics:
        return "Visit measurement, session replay, and product analytics."sv;
    case TrackerCategory::Social:
        return "Social widgets, share buttons, and social network pixels."sv;
    case TrackerCategory::Content:
        return "Embedded media, fonts, and other content from third parties."sv;
    case TrackerCategory::Fingerprinting:
        return "Scripts that identify a browser by its configuration."sv;
    case TrackerCategory::Consent:
        return "Consent banners and the services that manage them."sv;
    case TrackerCategory::Other:
        return "Trackers that do not fit another category."sv;
    }
    return "Trackers that do not fit another category."sv;
}

constexpr u32 tracker_category_bit(TrackerCategory category)
{
    return 1u << static_cast<u8>(category);
}

constexpr u32 all_tracker_categories_mask()
{
    return (1u << TRACKER_CATEGORIES.size()) - 1;
}

WEBCOMMON_API Optional<TrackerCategory> tracker_category_from_string(StringView);

struct TrackerInfo {
    String company;
    TrackerCategory category { TrackerCategory::Other };
};

struct TrackerCatalogMetadata {
    String version;
    size_t entry_count { 0 };
    bool from_bundled_catalog { true };
};

// The company and category of the best-known tracker whose domain is a suffix of the host, if any.
WEBCOMMON_API Optional<TrackerInfo> tracker_info_for_host(StringView host);

// A first-party host whose DNS name is an alias of a tracker, which the catalog alone cannot see.
WEBCOMMON_API Optional<TrackerInfo> cname_tracker_info_for_host(StringView host);
WEBCOMMON_API void remember_cname_target(StringView host, StringView target);

// Replaces the catalog with a JSON object of the form:
// { "version": "2026.12.1", "entries": [ { "domain": "doubleclick.net", "company": "Google", "category": "advertising" }, ... ] }
WEBCOMMON_API ErrorOr<void> load_tracker_catalog_from_json(StringView);
WEBCOMMON_API ErrorOr<void> load_tracker_catalog_from_json(JsonValue const&);
WEBCOMMON_API void reset_tracker_catalog_to_bundled();
WEBCOMMON_API TrackerCatalogMetadata tracker_catalog_metadata();

}
