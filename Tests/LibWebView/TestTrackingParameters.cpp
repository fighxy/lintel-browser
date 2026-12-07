/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <LibTest/TestCase.h>
#include <LibURL/Parser.h>
#include <LibWebCommon/TrackingParameters.h>

TEST_CASE(removes_tracking_parameters_and_keeps_the_rest)
{
    auto url = URL::Parser::basic_parse("https://example.com/page?utm_source=newsletter&id=42&gclid=abc&q=hello"sv);
    VERIFY(url.has_value());
    EXPECT_EQ(WebView::strip_tracking_parameters(*url), 2u);
    EXPECT_EQ(url->serialize(), "https://example.com/page?id=42&q=hello"_string);
}

TEST_CASE(removes_a_query_that_only_holds_tracking_parameters)
{
    auto url = URL::Parser::basic_parse("https://example.com/page?utm_source=newsletter&fbclid=abc"sv);
    VERIFY(url.has_value());
    EXPECT_EQ(WebView::strip_tracking_parameters(*url), 2u);
    EXPECT_EQ(url->serialize(), "https://example.com/page"_string);
}

TEST_CASE(leaves_a_query_without_tracking_parameters_alone)
{
    auto url = URL::Parser::basic_parse("https://example.com/page?id=42&q=hello"sv);
    VERIFY(url.has_value());
    EXPECT_EQ(WebView::strip_tracking_parameters(*url), 0u);
    EXPECT_EQ(url->serialize(), "https://example.com/page?id=42&q=hello"_string);
}

TEST_CASE(tracking_parameter_matching_ignores_case)
{
    EXPECT(WebView::is_tracking_parameter("UTM_Source"sv));
    EXPECT(WebView::is_tracking_parameter("Gclid"sv));
    EXPECT(!WebView::is_tracking_parameter("id"sv));
}
