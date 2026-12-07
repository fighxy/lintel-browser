/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/StringView.h>
#include <AK/Types.h>
#include <LibURL/URL.h>
#include <LibWebCommon/Export.h>

namespace WebView {

// Whether a query parameter only says where a visit came from, and never changes what the page shows.
WEBCOMMON_API bool is_tracking_parameter(StringView name);

// Removes the tracking parameters from the URL's query and returns how many were removed.
WEBCOMMON_API size_t strip_tracking_parameters(URL::URL&);

}
