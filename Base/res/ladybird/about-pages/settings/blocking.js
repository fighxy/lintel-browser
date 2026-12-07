const contentBlockerLists = document.querySelector("#content-blocker-lists");
const languageLists = document.querySelector("#language-content-blocker-lists");
const updateLists = document.querySelector("#update-content-blocker-lists");
const addFilterList = document.querySelector("#add-filter-list");
const addFilterListForm = document.querySelector("#add-filter-list-form");
const subscriptionUrl = document.querySelector("#custom-content-blocker-subscription-url");
const addSubscription = document.querySelector("#add-content-blocker-subscription");
const subscriptionStatus = document.querySelector("#custom-content-blocker-subscription-status");
const localListPicker = document.querySelector("#local-content-blocker-list-picker");
const importLocalList = document.querySelector("#import-local-content-blocker-list");
const localListStatus = document.querySelector("#local-content-blocker-list-status");
const disabledSitesSection = document.querySelector("#content-blocker-disabled-sites-section");
const disabledSites = document.querySelector("#content-blocker-disabled-sites");
const allowlistSite = document.querySelector("#content-blocker-allowlist-site");
const addAllowlistSite = document.querySelector("#add-content-blocker-allowlist-site");
const allowlistStatus = document.querySelector("#content-blocker-allowlist-status");
const trackerCategories = document.querySelector("#tracker-categories");
const trackerCatalogSummary = document.querySelector("#tracker-catalog-summary");
const trackerCatalogPicker = document.querySelector("#tracker-catalog-picker");
const importTrackerCatalog = document.querySelector("#import-tracker-catalog");
const resetTrackerCatalog = document.querySelector("#reset-tracker-catalog");
const trackerCatalogStatus = document.querySelector("#tracker-catalog-status");
const customFilters = document.querySelector("#custom-content-blocker-filters");
const saveCustomFilters = document.querySelector("#save-custom-content-blocker-filters");
const customFiltersStatus = document.querySelector("#custom-content-blocker-filters-status");
const enableContentBlocking = document.querySelector("#enable-content-blocking");
const hideCookieBanners = document.querySelector("#hide-cookie-banners");
const stripTrackingParameters = document.querySelector("#strip-tracking-parameters");
const detectCnameCloaking = document.querySelector("#detect-cname-cloaking");
const privacyTrackersDetected = document.querySelector("#privacy-trackers-detected");
const privacyTrackersBlocked = document.querySelector("#privacy-trackers-blocked");
const privacyTrackingParameters = document.querySelector("#privacy-tracking-parameters");
const privacyCnameTrackers = document.querySelector("#privacy-cname-trackers");
const privacyCookieBanners = document.querySelector("#privacy-cookie-banners");
const privacyTopCompanies = document.querySelector("#privacy-top-companies");
const privacyTopCategories = document.querySelector("#privacy-top-categories");
const privacyTopSites = document.querySelector("#privacy-top-sites");
const resetPrivacyStats = document.querySelector("#reset-privacy-stats");

const maximumCustomFilterSize = 4 * 1024 * 1024;

let updateTimer;
let savedCustomFilters = "";

function createListRow(list, removable = false) {
    const row = document.querySelector("#filter-list-row").content.firstElementChild.cloneNode(true);
    const toggle = row.querySelector("input");
    const label = row.querySelector("label");
    const labelText = row.querySelector(".label");
    const details = row.querySelector(".description");

    const id = `content-blocker-list-${list.identifier}`;
    const name = list.name ?? list.url;

    toggle.id = id;
    label.htmlFor = id;
    labelText.textContent = name;

    // A list added by the user has no description of its own, so it is described by where it comes from.
    details.textContent = list.description || (list.url ? new URL(list.url).host : "Local file");

    toggle.checked = list.enabled;
    toggle.addEventListener("change", () => {
        ladybird.sendMessage("setContentBlockerListEnabled", { identifier: list.identifier, enabled: toggle.checked });
    });

    const remove = row.querySelector("button");
    if (removable) {
        remove.setAttribute("aria-label", `Remove ${name}`);
        remove.addEventListener("click", () => ladybird.sendMessage("removeContentBlockerList", list.identifier));
    } else {
        remove.remove();
    }

    return row;
}

function createTrackerCategoryRow(category) {
    const row = document.querySelector("#tracker-category-row").content.firstElementChild.cloneNode(true);
    const toggle = row.querySelector("input");
    const label = row.querySelector("label");
    const labelText = row.querySelector(".label");
    const details = row.querySelector(".description");

    const id = `tracker-category-${category.value}`;
    toggle.id = id;
    label.htmlFor = id;
    labelText.textContent = category.name;
    details.textContent = category.description;
    toggle.checked = category.enabled;
    toggle.addEventListener("change", () => {
        ladybird.sendMessage("setContentBlockerCategoryEnabled", {
            category: category.value,
            enabled: toggle.checked,
        });
    });

    return row;
}

function createDisabledSiteRow(site) {
    const row = document.createElement("div");

    const tile = document.createElement("span");
    tile.className = "letter-tile";
    tile.setAttribute("aria-hidden", "true");
    tile.textContent = site.charAt(0).toUpperCase();

    const name = document.createElement("span");
    name.className = "item-name";
    name.textContent = site;

    const turnBackOn = document.createElement("button");
    turnBackOn.className = "link-button";
    turnBackOn.textContent = "Turn back on";
    turnBackOn.setAttribute("aria-label", `Turn content blocking back on for ${site}`);
    turnBackOn.addEventListener("click", () => {
        ladybird.sendMessage("setContentBlockerEnabledForSite", { site, enabled: true });
    });

    row.append(tile, name, turnBackOn);
    return row;
}

function showTopList(element, entries) {
    if (!entries || entries.length === 0) {
        element.textContent = "None yet.";
        return;
    }

    element.replaceChildren(...entries.map(entry => {
        const row = document.createElement("div");
        row.className = "control-row";
        const name = document.createElement("span");
        name.className = "item-name";
        name.textContent = entry.name;
        const count = document.createElement("span");
        count.className = "description";
        count.textContent = String(entry.count);
        row.append(name, count);
        return row;
    }));
}

function loadPrivacyStats(settings) {
    if (Object.hasOwn(settings, "privacyStats")) {
        const stats = settings.privacyStats;
        privacyTrackersDetected.textContent = String(stats.trackersDetected);
        privacyTrackersBlocked.textContent = String(stats.trackersBlocked);
        privacyTrackingParameters.textContent = String(stats.trackingParametersStripped);
        privacyCnameTrackers.textContent = String(stats.cnameTrackersDetected);
        showTopList(privacyTopCompanies, stats.topCompanies);
        showTopList(privacyTopCategories, stats.topCategories);
        showTopList(privacyTopSites, stats.topSites);
    }

    if (Object.hasOwn(settings, "privacy"))
        privacyCookieBanners.textContent = settings.privacy.hideCookieBanners ? "Hidden by built-in rules" : "Off";
}

function loadSettings(settings) {
    loadPrivacyStats(settings);
    if (Object.hasOwn(settings, "contentBlockers")) {
        const contentBlockers = settings.contentBlockers;
        enableContentBlocking.checked = contentBlockers.enabled;

        if (customFilters.value === savedCustomFilters) {
            customFilters.value = contentBlockers.customFilters;
        }

        savedCustomFilters = contentBlockers.customFilters;

        const sites = [...(contentBlockers.disabledSites ?? [])].sort();
        disabledSites.replaceChildren(...sites.map(createDisabledSiteRow));
        disabledSitesSection.hidden = sites.length === 0;
    }

    if (Object.hasOwn(settings, "privacy")) {
        hideCookieBanners.checked = settings.privacy.hideCookieBanners;
        stripTrackingParameters.checked = settings.privacy.stripTrackingParameters;
        detectCnameCloaking.checked = settings.privacy.detectCnameCloaking;
    }

    if (Object.hasOwn(settings, "trackerCategories")) {
        trackerCategories.replaceChildren(...settings.trackerCategories.map(createTrackerCategoryRow));
    }

    if (Object.hasOwn(settings, "trackerCatalog")) {
        const catalog = settings.trackerCatalog;
        const source = catalog.bundled ? "Bundled catalog" : "Imported catalog";
        const version = !catalog.bundled && catalog.version ? ` (${catalog.version})` : "";
        trackerCatalogSummary.textContent = `${source}${version}: ${catalog.entryCount} trackers`;
    }

    if (Object.hasOwn(settings, "contentBlockerLists")) {
        contentBlockerLists.replaceChildren();
        languageLists.replaceChildren();

        for (const list of settings.contentBlockerLists) {
            const container = list.builtIn && list.languageSpecific ? languageLists : contentBlockerLists;
            container.append(createListRow(list, !list.builtIn));
        }
    }

    if (Object.hasOwn(settings, "contentBlockerListUpdateInProgress")) {
        updateLists.disabled = settings.contentBlockerListUpdateInProgress;
        updateLists.innerText = settings.contentBlockerListUpdateInProgress ? "Updating…" : "Update enabled lists";

        clearInterval(updateTimer);
        if (settings.contentBlockerListUpdateInProgress) {
            updateTimer = setInterval(() => ladybird.sendMessage("refreshSettings"), 1000);
        }
    }
}

addFilterList.addEventListener("click", () => {
    addFilterListForm.hidden = !addFilterListForm.hidden;
    addFilterList.setAttribute("aria-expanded", String(!addFilterListForm.hidden));
    if (!addFilterListForm.hidden) subscriptionUrl.focus();
});

enableContentBlocking.addEventListener("change", () => {
    ladybird.sendMessage("setContentBlockerEnabled", enableContentBlocking.checked);
});

hideCookieBanners.addEventListener("change", () => {
    ladybird.sendMessage("setHideCookieBanners", hideCookieBanners.checked);
});

stripTrackingParameters.addEventListener("change", () => {
    ladybird.sendMessage("setStripTrackingParameters", stripTrackingParameters.checked);
});

detectCnameCloaking.addEventListener("change", () => {
    ladybird.sendMessage("setDetectCnameCloaking", detectCnameCloaking.checked);
});

resetPrivacyStats.addEventListener("click", () => {
    ladybird.sendMessage("resetPrivacyStats");
});

addAllowlistSite.addEventListener("click", () => {
    const value = allowlistSite.value.trim();
    if (!value) {
        allowlistStatus.innerText = "Enter a site hostname.";
        return;
    }

    let host;
    try {
        host = new URL(ensureURLHasScheme(value)).hostname;
    } catch {
        allowlistStatus.innerText = "Enter a valid site hostname.";
        return;
    }

    if (!host) {
        allowlistStatus.innerText = "Enter a valid site hostname.";
        return;
    }

    ladybird.sendMessage("setContentBlockerEnabledForSite", { site: host, enabled: false });
    allowlistSite.value = "";
    allowlistStatus.innerText = "Added to the allowlist.";
});

allowlistSite.addEventListener("keydown", event => {
    if (event.key === "Enter")
        addAllowlistSite.click();
});

importTrackerCatalog.addEventListener("click", () => trackerCatalogPicker.click());
trackerCatalogPicker.addEventListener("change", async () => {
    const file = trackerCatalogPicker.files[0];
    if (!file) {
        return;
    }
    if (file.size > 4 * 1024 * 1024) {
        trackerCatalogStatus.innerText = "The selected catalog is larger than 4 MiB.";
        trackerCatalogPicker.value = "";
        return;
    }

    const catalog = (await file.text()).replace(/^\uFEFF/, "").replace(/\r\n?/g, "\n");
    ladybird.sendMessage("importTrackerCatalog", catalog);
    trackerCatalogPicker.value = "";
});

resetTrackerCatalog.addEventListener("click", () => {
    ladybird.sendMessage("resetTrackerCatalog");
});

addSubscription.addEventListener("click", () => {
    subscriptionUrl.value = ensureURLHasScheme(subscriptionUrl.value);
    if (!subscriptionUrl.reportValidity() || subscriptionUrl.value.length === 0) {
        return;
    }
    const url = new URL(subscriptionUrl.value);
    if (url.protocol !== "http:" && url.protocol !== "https:") {
        subscriptionStatus.innerText = "Enter an HTTP or HTTPS URL.";
        return;
    }
    ladybird.sendMessage("addCustomContentBlockerSubscription", subscriptionUrl.value);
    subscriptionUrl.value = "";
});

updateLists.addEventListener("click", () => {
    ladybird.sendMessage("updateContentBlockerLists");
});

importLocalList.addEventListener("click", () => localListPicker.click());
localListPicker.addEventListener("change", async () => {
    const file = localListPicker.files[0];
    if (!file) {
        return;
    }
    if (file.size > 64 * 1024 * 1024) {
        localListStatus.innerText = "The selected list is larger than 64 MiB.";
        localListPicker.value = "";
        return;
    }
    const data = {
        name: file.name,
        contents: await file.text(),
    };
    // IPC's JSON serializer uses six-byte escapes for carriage returns and form feeds.
    const serialized = JSON.stringify(data, (_, value) =>
        typeof value === "string" ? value.replace(/[\r\f]/g, "\0") : value
    );
    // Leave room for the IPC message headers and method name.
    const maximumPayloadSize = 64 * 1024 * 1024 - 1024;
    if (
        serialized.length > maximumPayloadSize ||
        new TextEncoder().encode(serialized).byteLength > maximumPayloadSize
    ) {
        localListStatus.innerText = "The encoded list is too large to import.";
        localListPicker.value = "";
        return;
    }
    ladybird.sendMessage("importLocalContentBlockerList", data);
    localListPicker.value = "";
});

saveCustomFilters.addEventListener("click", () => {
    if (new TextEncoder().encode(customFilters.value).byteLength > maximumCustomFilterSize) {
        customFiltersStatus.innerText = "Custom filters must be 4 MiB or smaller.";
        customFilters.focus();
        return;
    }
    ladybird.sendMessage("setCustomContentBlockerFilters", customFilters.value);
    customFiltersStatus.innerText = "Saved";
});

setInterval(() => {
    const panel = document.querySelector("#tab-privacy");
    if (panel && panel.classList.contains("active"))
        ladybird.sendMessage("refreshSettings");
}, 3000);

document.addEventListener("WebUIMessage", event => {
    if (event.detail.name === "loadSettings") {
        loadSettings(event.detail.data);
    } else if (event.detail.name === "contentBlockerResult") {
        const result = event.detail.data;
        let status = localListStatus;
        if (result.operation === "subscription")
            status = subscriptionStatus;
        else if (result.operation === "tracker-catalog")
            status = trackerCatalogStatus;
        status.innerText = result.message;
    }
});
