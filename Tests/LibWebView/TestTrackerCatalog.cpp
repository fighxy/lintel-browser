/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibTest/TestCase.h>
#include <LibWebCommon/TrackerCatalog.h>

TEST_CASE(recognizes_a_known_tracker_host)
{
    auto tracker = WebView::tracker_info_for_host("doubleclick.net"sv);
    VERIFY(tracker.has_value());
    EXPECT(tracker->company == "Google"sv);
    EXPECT(tracker->category == WebView::TrackerCategory::Advertising);
}

TEST_CASE(recognizes_a_subdomain_of_a_known_tracker)
{
    auto tracker = WebView::tracker_info_for_host("stats.g.doubleclick.net"sv);
    VERIFY(tracker.has_value());
    EXPECT(tracker->company == "Google"sv);
    EXPECT(tracker->category == WebView::TrackerCategory::Advertising);
}

TEST_CASE(does_not_recognize_a_lookalike_host)
{
    EXPECT(!WebView::tracker_info_for_host("notdoubleclick.net"sv).has_value());
}

TEST_CASE(recognizes_a_host_with_a_root_dot)
{
    auto tracker = WebView::tracker_info_for_host("www.google-analytics.com."sv);
    VERIFY(tracker.has_value());
    EXPECT(tracker->company == "Google"sv);
    EXPECT(tracker->category == WebView::TrackerCategory::Analytics);
}

TEST_CASE(does_not_recognize_an_unknown_host)
{
    EXPECT(!WebView::tracker_info_for_host("example.com"sv).has_value());
}

TEST_CASE(relates_a_first_party_alias_to_its_tracker_target)
{
    WebView::reset_tracker_catalog_to_bundled();
    WebView::remember_cname_target("metrics.example.com"sv, "doubleclick.net"sv);

    auto tracker = WebView::cname_tracker_info_for_host("metrics.example.com"sv);
    VERIFY(tracker.has_value());
    EXPECT(tracker->company == "Google"sv);
    EXPECT(tracker->category == WebView::TrackerCategory::Advertising);

    // The alias is not a catalog entry by itself.
    EXPECT(!WebView::cname_tracker_info_for_host("other.example.com"sv).has_value());

    WebView::reset_tracker_catalog_to_bundled();
}

TEST_CASE(parses_tracker_category_names)
{
    EXPECT(WebView::tracker_category_from_string("analytics"sv) == WebView::TrackerCategory::Analytics);
    EXPECT(WebView::tracker_category_from_string("Fingerprinting"sv) == WebView::TrackerCategory::Fingerprinting);
    EXPECT(!WebView::tracker_category_from_string("unknown"sv).has_value());
}

TEST_CASE(loads_a_tracker_catalog_from_json)
{
    auto json = R"({
        "version": "test-1",
        "entries": [
            { "domain": "tracker.test", "company": "Test Co", "category": "analytics" }
        ]
    })"sv;

    EXPECT(!WebView::load_tracker_catalog_from_json(json).is_error());

    auto tracker = WebView::tracker_info_for_host("sub.tracker.test"sv);
    VERIFY(tracker.has_value());
    EXPECT(tracker->company == "Test Co"sv);
    EXPECT(tracker->category == WebView::TrackerCategory::Analytics);

    auto metadata = WebView::tracker_catalog_metadata();
    EXPECT(metadata.version == "test-1"sv);
    EXPECT_EQ(metadata.entry_count, 1u);
    EXPECT(!metadata.from_bundled_catalog);

    WebView::reset_tracker_catalog_to_bundled();
}
