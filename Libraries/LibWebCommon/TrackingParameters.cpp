/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#include <AK/Array.h>
#include <AK/StringBuilder.h>
#include <AK/StringView.h>
#include <LibWebCommon/TrackingParameters.h>

namespace WebView {

namespace {

static constexpr Array TRACKING_PARAMETER_NAMES {
    "_ga"sv, "_gl"sv, "dclid"sv, "fbclid"sv, "gbraid"sv, "gclid"sv, "gclsrc"sv, "gad_source"sv,
    "igshid"sv, "li_fat_id"sv, "mc_cid"sv, "mc_eid"sv, "mkt_tok"sv, "msclkid"sv, "oly_anon_id"sv,
    "oly_enc_id"sv, "rb_clickid"sv, "s_cid"sv, "scm"sv, "si"sv, "spm"sv, "srsltid"sv, "ttclid"sv,
    "twclid"sv, "vero_conv"sv, "vero_id"sv, "wbraid"sv, "yclid"sv, "zx"sv,
    "fb_action_ids"sv, "fb_action_types"sv, "fb_source"sv, "fb_ref"sv, "action_object_map"sv,
    "action_type_map"sv, "action_ref_map"sv, "hmb_campaign"sv, "hmb_medium"sv, "hmb_source"sv,
    "irclickid"sv, "_openstat"sv, "sc_cid"sv,
    "_hsenc"sv, "_hsmi"sv, "__hsfp"sv, "__hssc"sv, "__hstc"sv, "hsctatracking"sv,
    "elqtrack"sv, "elqtrackid"sv, "epik"sv, "pk_campaign"sv, "pk_kwd"sv, "piwik_campaign"sv,
    "piwik_kwd"sv, "mtm_campaign"sv, "mtm_cid"sv, "mtm_content"sv, "mtm_group"sv, "mtm_medium"sv,
    "mtm_placement"sv, "mtm_source"sv, "trk_contact"sv, "trk_msg"sv, "trk_module"sv, "trk_sid"sv,
    "smid"sv, "smtyp"sv, "wickedid"sv, "hsa_acc"sv, "hsa_ad"sv, "hsa_cam"sv, "hsa_grp"sv,
    "hsa_kw"sv, "hsa_mt"sv, "hsa_net"sv, "hsa_src"sv, "hsa_tgt"sv, "hsa_ver"sv,
};

static bool has_tracking_prefix(StringView name)
{
    return name.starts_with("utm_"sv, CaseSensitivity::CaseInsensitive)
        || name.starts_with("hsa_"sv, CaseSensitivity::CaseInsensitive)
        || name.starts_with("mtm_"sv, CaseSensitivity::CaseInsensitive)
        || name.starts_with("oly_"sv, CaseSensitivity::CaseInsensitive)
        || name.starts_with("pk_"sv, CaseSensitivity::CaseInsensitive)
        || name.starts_with("piwik_"sv, CaseSensitivity::CaseInsensitive)
        || name.starts_with("trk_"sv, CaseSensitivity::CaseInsensitive)
        || name.starts_with("vero_"sv, CaseSensitivity::CaseInsensitive);
}

static StringView parameter_name(StringView parameter)
{
    auto equals = parameter.find('=');
    if (!equals.has_value())
        return parameter;
    return parameter.substring_view(0, *equals);
}

}

bool is_tracking_parameter(StringView name)
{
    if (name.is_empty())
        return false;

    if (has_tracking_prefix(name))
        return true;

    for (auto tracking_name : TRACKING_PARAMETER_NAMES) {
        if (name.equals_ignoring_ascii_case(tracking_name))
            return true;
    }

    return false;
}

size_t strip_tracking_parameters(URL::URL& url)
{
    auto query = url.query();
    if (!query.has_value())
        return 0;

    StringBuilder kept_query;
    size_t removed = 0;

    query->for_each_split_view('&', SplitBehavior::Nothing, [&](StringView parameter) {
        if (is_tracking_parameter(parameter_name(parameter))) {
            ++removed;
            return;
        }

        if (!kept_query.is_empty())
            kept_query.append('&');
        kept_query.append(parameter);
    });

    if (removed == 0)
        return 0;

    if (kept_query.is_empty())
        url.set_query({});
    else
        url.set_query(Optional<StringView> { kept_query.string_view() });

    return removed;
}

}
