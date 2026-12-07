/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/QuickSort.h>
#include <LibWebView/PrivacyStats.h>

namespace WebView {

static constexpr size_t TOP_COUNT = 5;

PrivacyStats& PrivacyStats::the()
{
    static auto* stats = new PrivacyStats;
    return *stats;
}

void PrivacyStats::record_count(HashMap<String, size_t>& counts, StringView name)
{
    if (name.is_empty())
        return;

    auto key = MUST(String::from_utf8(name));
    if (auto existing = counts.get(key); existing.has_value())
        counts.set(move(key), *existing + 1);
    else
        counts.set(move(key), 1);
}

void PrivacyStats::record_tracker(StringView site, StringView company, StringView category, bool blocked)
{
    MutexLocker locker(m_mutex);

    ++m_trackers_detected;
    if (blocked)
        ++m_trackers_blocked;

    record_count(m_companies, company);
    record_count(m_categories, category);
    record_count(m_sites, site);
}

void PrivacyStats::record_tracker_blocked()
{
    MutexLocker locker(m_mutex);
    ++m_trackers_blocked;
}

void PrivacyStats::record_cname(StringView site, [[maybe_unused]] StringView host, StringView company, StringView category, bool blocked)
{
    {
        MutexLocker locker(m_mutex);
        ++m_cname_trackers_detected;
    }

    record_tracker(site, company, category, blocked);
}

void PrivacyStats::record_tracking_parameters_stripped(size_t count)
{
    if (count == 0)
        return;

    MutexLocker locker(m_mutex);
    m_tracking_parameters_stripped += count;
}

void PrivacyStats::reset()
{
    MutexLocker locker(m_mutex);
    m_trackers_detected = 0;
    m_trackers_blocked = 0;
    m_tracking_parameters_stripped = 0;
    m_cname_trackers_detected = 0;
    m_companies.clear();
    m_categories.clear();
    m_sites.clear();
}

static Vector<PrivacyStats::Count> top_counts(HashMap<String, size_t> const& counts)
{
    Vector<PrivacyStats::Count> result;
    result.ensure_capacity(counts.size());
    for (auto const& [name, count] : counts)
        result.unchecked_append({ name, count });

    quick_sort(result, [](auto const& left, auto const& right) {
        if (left.count != right.count)
            return left.count > right.count;
        return left.name < right.name;
    });

    if (result.size() > TOP_COUNT)
        result.shrink(TOP_COUNT);
    return result;
}

PrivacyStats::Snapshot PrivacyStats::snapshot() const
{
    MutexLocker locker(m_mutex);
    return {
        .trackers_detected = m_trackers_detected,
        .trackers_blocked = m_trackers_blocked,
        .tracking_parameters_stripped = m_tracking_parameters_stripped,
        .cname_trackers_detected = m_cname_trackers_detected,
        .top_companies = top_counts(m_companies),
        .top_categories = top_counts(m_categories),
        .top_sites = top_counts(m_sites),
    };
}

}
