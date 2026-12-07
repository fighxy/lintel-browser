/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <AK/StringView.h>

namespace WebView {

// Hides the consent banners that the common consent frameworks put over a page. It is deliberately limited to their
// own roots, so a class that merely contains the word "consent" stays visible.
inline constexpr StringView cookie_banner_hiding_style_sheet = R"(
#onetrust-consent-sdk,
#onetrust-banner-sdk,
#onetrust-pc-sdk,
.onetrust-pc-dark-filter,
#CybotCookiebotDialog,
#CybotCookiebotDialogBodyUnderlay,
#CookiebotWidget,
#didomi-host,
#didomi-notice,
#didomi-popup,
.didomi-popup-container,
#usercentrics-root,
#uc-center-container,
#uc-banner-modal,
#truste-consent-track,
#truste-consent-content,
.truste_overlay,
.truste_box_overlay,
#qc-cmp2-container,
#qc-cmp2-ui,
#sp_message_container_1,
[id^="sp_message_container_"],
#iubenda-cs-banner,
.iubenda-cs-container,
#cookie-law-info-bar,
#cookie-law-info-again,
.cli-modal,
.cli-modal-backdrop,
#cmplz-cookiebanner-container,
.cmplz-cookiebanner,
#BorlabsCookieBox,
#BorlabsCookieBoxWrap,
#cookiescript_injected,
#cookiescript_badge,
.cookiescript_container,
.cky-consent-container,
.cky-overlay,
.cky-modal,
#termly-code-snippet-support,
#axeptio_overlay,
.axeptio_mount,
#tarteaucitronRoot,
.osano-cm-window,
.osano-cm-dialog,
#cmpbox,
#cmpbox2,
#usercentrics-cmp-ui,
#usercentrics-button,
#cookie-notice,
#cookie-notice-container,
.cookie-notice-container,
#cookieconsent,
#cookieConsent,
#cookie-consent,
#cookie-banner,
#cookiebanner,
.cookie-banner,
.cookie-consent,
.cookie-consent-banner,
.cookie-notice,
.cc-window,
.cc-banner,
.cc-overlay,
.cc-revoke,
.fc-consent-root,
.fc-dialog-overlay,
.fc-dialog,
#gdpr-banner,
.gdpr-banner,
.gdpr-consent,
.consent-banner,
.consent-modal,
.consent-overlay,
#consent-banner,
#consent-modal,
.cmp-container,
.cmp-banner,
[class*="cookie-banner"],
[id*="cookie-banner"],
[class*="cookie-consent"],
[id*="cookie-consent"] {
    display: none !important;
}

html:has(#onetrust-consent-sdk),
body:has(#onetrust-consent-sdk),
html:has(#CybotCookiebotDialog),
body:has(#CybotCookiebotDialog),
html:has(#didomi-host),
body:has(#didomi-host),
html:has(#usercentrics-root),
body:has(#usercentrics-root),
html:has(.fc-consent-root),
body:has(.fc-consent-root),
html:has(#qc-cmp2-container),
body:has(#qc-cmp2-container),
html:has(#iubenda-cs-banner),
body:has(#iubenda-cs-banner),
html:has(#BorlabsCookieBox),
body:has(#BorlabsCookieBox),
html:has(#tarteaucitronRoot),
body:has(#tarteaucitronRoot),
html:has(.osano-cm-window),
body:has(.osano-cm-window),
html:has(#cookiescript_injected),
body:has(#cookiescript_injected) {
    overflow: auto !important;
}
)"sv;

}
