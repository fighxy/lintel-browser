/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/Array.h>
#include <AK/CharacterTypes.h>
#include <AK/HashMap.h>
#include <AK/JsonArray.h>
#include <AK/JsonObject.h>
#include <AK/JsonValue.h>
#include <AK/Mutex.h>
#include <AK/String.h>
#include <AK/StringView.h>
#include <AK/Vector.h>
#include <LibWebCommon/TrackerCatalog.h>

namespace WebView {

namespace {

static constexpr size_t MAX_CATALOG_JSON_BYTES = 4 * MiB;
static constexpr size_t MAX_CATALOG_ENTRIES = 50'000;

struct BundledCatalogEntry {
    StringView domain;
    StringView company;
    TrackerCategory category;
};

struct CatalogEntry {
    String company;
    TrackerCategory category { TrackerCategory::Other };
};

// A deliberately short list of the trackers a page is most likely to load. A catalog imported in the settings replaces
// it; these entries make the privacy UI useful before that exists.
static constexpr Array BUNDLED_CATALOG {
    BundledCatalogEntry { "doubleclick.net"sv, "Google"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "googlesyndication.com"sv, "Google"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "googleadservices.com"sv, "Google"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "adservice.google.com"sv, "Google"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "amazon-adsystem.com"sv, "Amazon"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "adnxs.com"sv, "Microsoft"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "adsrvr.org"sv, "The Trade Desk"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "criteo.com"sv, "Criteo"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "criteo.net"sv, "Criteo"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "taboola.com"sv, "Taboola"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "outbrain.com"sv, "Outbrain"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "rubiconproject.com"sv, "Magnite"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "pubmatic.com"sv, "PubMatic"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "casalemedia.com"sv, "Index Exchange"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "openx.net"sv, "OpenX"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "smartadserver.com"sv, "Equativ"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "2mdn.net"sv, "Google"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "googletagservices.com"sv, "Google"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "serving-sys.com"sv, "Amazon"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "moatads.com"sv, "Oracle"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "demdex.net"sv, "Adobe"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "everesttech.net"sv, "Adobe"sv, TrackerCategory::Advertising },

    BundledCatalogEntry { "google-analytics.com"sv, "Google"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "omtrdc.net"sv, "Adobe"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "2o7.net"sv, "Adobe"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "krxd.net"sv, "Salesforce"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "at-o.net"sv, "AT Internet"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "matomo.cloud"sv, "Matomo"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "clarity.ms"sv, "Microsoft"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "bat.bing.com"sv, "Microsoft"sv, TrackerCategory::Advertising },
    BundledCatalogEntry { "googletagmanager.com"sv, "Google"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "scorecardresearch.com"sv, "Comscore"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "quantserve.com"sv, "Quantcast"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "hotjar.com"sv, "Hotjar"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "mixpanel.com"sv, "Mixpanel"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "segment.com"sv, "Twilio"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "segment.io"sv, "Twilio"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "nr-data.net"sv, "New Relic"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "newrelic.com"sv, "New Relic"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "mc.yandex.ru"sv, "Yandex"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "ad.mail.ru"sv, "VK"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "top-fwz1.mail.ru"sv, "VK"sv, TrackerCategory::Analytics },
    BundledCatalogEntry { "sentry.io"sv, "Sentry"sv, TrackerCategory::Analytics },

    BundledCatalogEntry { "connect.facebook.net"sv, "Meta"sv, TrackerCategory::Social },
    BundledCatalogEntry { "facebook.com"sv, "Meta"sv, TrackerCategory::Social },
    BundledCatalogEntry { "ads-twitter.com"sv, "X"sv, TrackerCategory::Social },
    BundledCatalogEntry { "analytics.twitter.com"sv, "X"sv, TrackerCategory::Social },
    BundledCatalogEntry { "ads.linkedin.com"sv, "LinkedIn"sv, TrackerCategory::Social },
    BundledCatalogEntry { "licdn.com"sv, "LinkedIn"sv, TrackerCategory::Social },
    BundledCatalogEntry { "analytics.tiktok.com"sv, "ByteDance"sv, TrackerCategory::Social },
    BundledCatalogEntry { "business-api.tiktok.com"sv, "ByteDance"sv, TrackerCategory::Social },
    BundledCatalogEntry { "pinimg.com"sv, "Pinterest"sv, TrackerCategory::Social },

    BundledCatalogEntry { "fingerprintjs.com"sv, "Fingerprint"sv, TrackerCategory::Fingerprinting },
    BundledCatalogEntry { "fpjs.io"sv, "Fingerprint"sv, TrackerCategory::Fingerprinting },
    BundledCatalogEntry { "iovation.com"sv, "TransUnion"sv, TrackerCategory::Fingerprinting },

    BundledCatalogEntry { "cookiebot.com"sv, "Usercentrics"sv, TrackerCategory::Consent },
    BundledCatalogEntry { "onetrust.com"sv, "OneTrust"sv, TrackerCategory::Consent },
    BundledCatalogEntry { "cookielaw.org"sv, "OneTrust"sv, TrackerCategory::Consent },
    BundledCatalogEntry { "trustarc.com"sv, "TrustArc"sv, TrackerCategory::Consent },
    BundledCatalogEntry { "quantcast.mgr.consensu.org"sv, "Quantcast"sv, TrackerCategory::Consent },
};

struct CatalogState {
    // The map's keys are views of the domains, so the domains stay here for as long as the map lives.
    Vector<String> domains;
    HashMap<StringView, CatalogEntry> entries;
    // First-party hosts whose DNS name is an alias of another name, by the alias's target.
    HashMap<String, String> cname_targets;
    String version;
    bool from_bundled_catalog { true };
};

static Mutex s_catalog_mutex;

static CatalogState make_bundled_catalog()
{
    CatalogState state;
    state.domains.ensure_capacity(BUNDLED_CATALOG.size());
    state.entries.ensure_capacity(BUNDLED_CATALOG.size());

    for (auto const& entry : BUNDLED_CATALOG) {
        state.domains.append(MUST(String::from_utf8(entry.domain)));
        state.entries.set(state.domains.last().bytes_as_string_view(), CatalogEntry { MUST(String::from_utf8(entry.company)), entry.category });
    }

    state.version = MUST(String::from_utf8("bundled"sv));
    state.from_bundled_catalog = true;
    return state;
}

static CatalogState& catalog_state()
{
    static auto* state = new CatalogState(make_bundled_catalog());
    return *state;
}

static ErrorOr<void> validate_domain(StringView domain)
{
    if (domain.is_empty() || domain.length() > 253)
        return Error::from_string_literal("Tracker domain must be between 1 and 253 characters");

    for (auto character : domain) {
        if (is_ascii_space(character) || character == '/' || character == '\\' || character == '?' || character == '#'
            || character == '@' || character == ':' || character == '*' || character == '[' || character == ']')
            return Error::from_string_literal("Tracker domain contains an invalid character");
    }

    return {};
}

}

Optional<TrackerCategory> tracker_category_from_string(StringView value)
{
    for (auto category : TRACKER_CATEGORIES) {
        if (value.equals_ignoring_ascii_case(tracker_category_setting_name(category))
            || value.equals_ignoring_ascii_case(tracker_category_name(category)))
            return category;
    }
    return {};
}

static String normalize_host(StringView host)
{
    // A host may end in a root dot, as in the wire form of a name.
    if (host.ends_with('.'))
        host = host.substring_view(0, host.length() - 1);
    return host.to_ascii_lowercase_string();
}

static Optional<TrackerInfo> find_tracker_in_catalog(CatalogState const& state, StringView host)
{
    // A catalog domain matches at a label boundary: stats.g.doubleclick.net looks up stats.g.doubleclick.net,
    // g.doubleclick.net, doubleclick.net, and net.
    auto remaining = host;
    while (!remaining.is_empty()) {
        if (auto entry = state.entries.get(remaining); entry.has_value())
            return TrackerInfo { entry->company, entry->category };

        auto dot = remaining.find('.');
        if (!dot.has_value())
            break;
        remaining = remaining.substring_view(*dot + 1);
    }

    return {};
}

Optional<TrackerInfo> tracker_info_for_host(StringView host)
{
    if (host.is_empty())
        return {};

    auto normalized_host = normalize_host(host);

    MutexLocker locker(s_catalog_mutex);
    auto const& state = catalog_state();

    if (auto target = state.cname_targets.get(normalized_host); target.has_value()) {
        if (auto info = find_tracker_in_catalog(state, *target); info.has_value())
            return info;
    }

    return find_tracker_in_catalog(state, normalized_host.bytes_as_string_view());
}

Optional<TrackerInfo> cname_tracker_info_for_host(StringView host)
{
    if (host.is_empty())
        return {};

    auto normalized_host = normalize_host(host);

    MutexLocker locker(s_catalog_mutex);
    auto const& state = catalog_state();

    auto target = state.cname_targets.get(normalized_host);
    if (!target.has_value())
        return {};

    return find_tracker_in_catalog(state, *target);
}

void remember_cname_target(StringView host, StringView target)
{
    if (host.is_empty() || target.is_empty())
        return;

    static constexpr size_t MAX_CNAME_TARGETS = 10'000;

    auto normalized_host = normalize_host(host);
    auto normalized_target = normalize_host(target);
    if (normalized_host == normalized_target)
        return;

    MutexLocker locker(s_catalog_mutex);
    auto& state = catalog_state();
    if (state.cname_targets.size() >= MAX_CNAME_TARGETS && !state.cname_targets.contains(normalized_host))
        return;

    state.cname_targets.set(move(normalized_host), move(normalized_target));
}

ErrorOr<void> load_tracker_catalog_from_json(StringView json)
{
    if (json.length() > MAX_CATALOG_JSON_BYTES)
        return Error::from_string_literal("Tracker catalog exceeds 4 MiB");

    // A catalog saved by an editor may start with a byte-order mark.
    if (json.starts_with("\xEF\xBB\xBF"sv))
        json = json.substring_view(3);

    return load_tracker_catalog_from_json(TRY(JsonValue::from_string(json)));
}

ErrorOr<void> load_tracker_catalog_from_json(JsonValue const& json)
{
    if (!json.is_object())
        return Error::from_string_literal("Tracker catalog must be a JSON object");

    auto const& object = json.as_object();
    auto entries_value = object.get_array("entries"sv);
    if (!entries_value.has_value())
        return Error::from_string_literal("Tracker catalog has no entries array");

    if (entries_value->size() > MAX_CATALOG_ENTRIES)
        return Error::from_string_literal("Tracker catalog has too many entries");

    CatalogState new_state;
    new_state.domains.ensure_capacity(entries_value->size());
    new_state.entries.ensure_capacity(entries_value->size());

    for (auto const& value : entries_value->values()) {
        if (!value.is_object())
            return Error::from_string_literal("Tracker catalog entry must be an object");

        auto const& entry = value.as_object();
        auto domain = entry.get_string("domain"sv);
        auto company = entry.get_string("company"sv);
        auto category = entry.get_string("category"sv);
        if (!domain.has_value() || !company.has_value() || !category.has_value())
            return Error::from_string_literal("Tracker catalog entry is missing a field");

        // Filter lists often spell a domain with a leading dot.
        auto normalized_domain = domain->bytes_as_string_view();
        if (normalized_domain.starts_with('.'))
            normalized_domain = normalized_domain.substring_view(1);
        if (normalized_domain.ends_with('.'))
            normalized_domain = normalized_domain.substring_view(0, normalized_domain.length() - 1);

        TRY(validate_domain(normalized_domain));
        auto parsed_category = tracker_category_from_string(*category);
        if (!parsed_category.has_value())
            return Error::from_string_literal("Tracker catalog entry has an unknown category");

        new_state.domains.append(normalized_domain.to_ascii_lowercase_string());
        new_state.entries.set(new_state.domains.last().bytes_as_string_view(), CatalogEntry { *company, *parsed_category });
    }

    if (new_state.entries.is_empty())
        return Error::from_string_literal("Tracker catalog has no entries");

    new_state.version = MUST(String::from_utf8("custom"sv));
    if (auto version_string = object.get_string("version"sv); version_string.has_value()) {
        if (version_string->byte_count() > 128)
            return Error::from_string_literal("Tracker catalog version is too long");
        new_state.version = *version_string;
    }
    new_state.from_bundled_catalog = false;

    MutexLocker locker(s_catalog_mutex);
    catalog_state() = move(new_state);
    return {};
}

void reset_tracker_catalog_to_bundled()
{
    auto bundled = make_bundled_catalog();
    MutexLocker locker(s_catalog_mutex);
    catalog_state() = move(bundled);
}

TrackerCatalogMetadata tracker_catalog_metadata()
{
    MutexLocker locker(s_catalog_mutex);
    auto const& state = catalog_state();
    return {
        .version = state.version,
        .entry_count = state.entries.size(),
        .from_bundled_catalog = state.from_bundled_catalog,
    };
}

}
