/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibTest/TestCase.h>
#include <LibWebView/PrivacyStats.h>

TEST_CASE(privacy_stats_count_trackers_and_blocked_requests)
{
    auto& stats = WebView::PrivacyStats::the();
    stats.reset();

    stats.record_tracker("example.com"sv, "Example Analytics"sv, "Analytics"sv, false);
    stats.record_tracker("example.com"sv, "Example Ads"sv, "Advertising"sv, true);
    stats.record_cname("example.com"sv, "metrics.example.com"sv, "Example Analytics"sv, "Analytics"sv, true);

    auto snapshot = stats.snapshot();

    EXPECT_EQ(snapshot.trackers_detected, 3u);
    EXPECT_EQ(snapshot.trackers_blocked, 2u);
    EXPECT_EQ(snapshot.cname_trackers_detected, 1u);
    EXPECT_EQ(snapshot.top_companies.first().name, "Example Analytics"_string);
    EXPECT_EQ(snapshot.top_companies.first().count, 2u);
    EXPECT_EQ(snapshot.top_sites.first().name, "example.com"_string);

    stats.reset();
}

TEST_CASE(privacy_stats_reset_clears_every_counter)
{
    auto& stats = WebView::PrivacyStats::the();
    stats.reset();

    stats.record_tracker("example.com"sv, "Example Ads"sv, "Advertising"sv, true);
    stats.record_tracking_parameters_stripped(3);
    stats.reset();

    auto snapshot = stats.snapshot();

    EXPECT_EQ(snapshot.trackers_detected, 0u);
    EXPECT_EQ(snapshot.trackers_blocked, 0u);
    EXPECT_EQ(snapshot.tracking_parameters_stripped, 0u);
    EXPECT_EQ(snapshot.cname_trackers_detected, 0u);
    EXPECT(snapshot.top_companies.is_empty());
    EXPECT(snapshot.top_categories.is_empty());
    EXPECT(snapshot.top_sites.is_empty());
}

TEST_CASE(privacy_stats_ignores_empty_names)
{
    auto& stats = WebView::PrivacyStats::the();
    stats.reset();

    stats.record_tracker({}, {}, {}, false);
    stats.record_tracking_parameters_stripped(0);

    auto snapshot = stats.snapshot();

    EXPECT_EQ(snapshot.trackers_detected, 1u);
    EXPECT(snapshot.top_companies.is_empty());
    EXPECT(snapshot.top_categories.is_empty());
    EXPECT(snapshot.top_sites.is_empty());

    stats.reset();
}
