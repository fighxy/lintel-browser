/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/HashMap.h>
#include <AK/Mutex.h>
#include <AK/String.h>
#include <AK/StringView.h>
#include <AK/Vector.h>
#include <LibWebView/Export.h>

namespace WebView {

// What the privacy features have done since the browser started. The settings page reads this; the privacy UI updates
// it as pages load.
class WEBVIEW_API PrivacyStats {
public:
    struct Count {
        String name;
        size_t count { 0 };
    };

    struct Snapshot {
        size_t trackers_detected { 0 };
        size_t trackers_blocked { 0 };
        size_t tracking_parameters_stripped { 0 };
        size_t cname_trackers_detected { 0 };
        Vector<Count> top_companies;
        Vector<Count> top_categories;
        Vector<Count> top_sites;
    };

    static PrivacyStats& the();

    void record_tracker(StringView site, StringView company, StringView category, bool blocked);
    void record_tracker_blocked();
    void record_cname(StringView site, StringView host, StringView company, StringView category, bool blocked);
    void record_tracking_parameters_stripped(size_t count);
    void reset();

    Snapshot snapshot() const;

private:
    PrivacyStats() = default;

    static void record_count(HashMap<String, size_t>& counts, StringView name);

    mutable Mutex m_mutex;
    size_t m_trackers_detected { 0 };
    size_t m_trackers_blocked { 0 };
    size_t m_tracking_parameters_stripped { 0 };
    size_t m_cname_trackers_detected { 0 };
    HashMap<String, size_t> m_companies;
    HashMap<String, size_t> m_categories;
    HashMap<String, size_t> m_sites;
};

}
