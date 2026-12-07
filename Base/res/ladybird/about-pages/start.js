/*
 * Copyright (c) 2026-present, the Ladybird developers.
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

const tiles = document.querySelector("#tiles");
const empty = document.querySelector("#empty");
const searchForm = document.querySelector("#search-form");
const searchInput = document.querySelector("#search-input");
const tileCount = document.querySelector("#tile-count");
const manageBookmarks = document.querySelector("#manage-bookmarks");

// A page of favorites is a page to scan, not a list of everything ever saved.
const MAXIMUM_TILES = 64;
const SAFE_TILE_PROTOCOLS = new Set(["http:", "https:"]);

let searchUrl = "";

function safe_url(url) {
    if (typeof url !== "string")
        return null;

    try {
        const parsed = new URL(url);
        return SAFE_TILE_PROTOCOLS.has(parsed.protocol) ? parsed : null;
    } catch {
        return null;
    }
}

function is_safe_search_url(url) {
    if (typeof url !== "string")
        return false;

    try {
        const protocol = new URL(url).protocol;
        return protocol === "http:" || protocol === "https:";
    } catch {
        return false;
    }
}

function flatten_bookmarks(items, result = []) {
    if (!Array.isArray(items))
        return result;

    for (const item of items) {
        if (!item || typeof item !== "object")
            continue;

        if (item.type === "folder")
            flatten_bookmarks(item.children, result);
        else if (item.type === "bookmark")
            result.push(item);

        if (result.length >= MAXIMUM_TILES)
            break;
    }

    return result;
}

function initial_for(bookmark, parsedUrl) {
    const title = typeof bookmark.title === "string" ? bookmark.title.trim() : "";
    if (title)
        return [...title][0].toUpperCase();

    const host = parsedUrl.hostname.replace(/^www\./, "");
    return (host[0] || "?").toUpperCase();
}

// A stable color for a site's fallback tile, so the same site keeps the same color between visits.
function color_for(host) {
    let hash = 0;
    for (const character of host)
        hash = (hash * 31 + character.codePointAt(0)) >>> 0;

    return `hsl(${hash % 360}, 46%, 46%)`;
}

function create_tile(bookmark) {
    const parsedUrl = safe_url(bookmark.url);
    if (!parsedUrl)
        return null;

    const title = (typeof bookmark.title === "string" && bookmark.title.trim()) || parsedUrl.hostname || bookmark.url;

    const link = document.createElement("a");
    link.className = "tile";
    link.href = parsedUrl.href;
    link.title = `${title}\n${bookmark.url}`;

    const icon = document.createElement("span");
    icon.className = "tile-icon";

    if (typeof bookmark.favicon === "string" && bookmark.favicon.length !== 0) {
        const image = document.createElement("img");
        image.src = `data:image/png;base64,${bookmark.favicon}`;
        image.alt = "";
        image.loading = "lazy";
        icon.append(image);
    } else {
        icon.classList.add("fallback");
        icon.style.background = color_for(parsedUrl.hostname);
        icon.textContent = initial_for(bookmark, parsedUrl);
    }

    const label = document.createElement("span");
    label.className = "tile-title";
    label.textContent = title;

    link.append(icon, label);
    return link;
}

function load_start_page(data) {
    if (typeof data !== "object" || data === null)
        return;

    if (typeof data.bookmarksUrl === "string" && data.bookmarksUrl.startsWith("about:"))
        manageBookmarks.href = data.bookmarksUrl;

    searchUrl = typeof data.searchUrl === "string" ? data.searchUrl : "";
    const searchName = typeof data.searchName === "string" && data.searchName ? data.searchName : "the web";

    searchForm.hidden = !is_safe_search_url(searchUrl);
    searchInput.placeholder = `Search ${searchName}`;

    const bookmarks = flatten_bookmarks(data.items);
    const elements = bookmarks.map(create_tile).filter(tile => tile !== null);

    tiles.replaceChildren(...elements);
    tiles.hidden = elements.length === 0;
    empty.hidden = elements.length !== 0;

    if (elements.length === 0)
        tileCount.textContent = "";
    else if (elements.length === 1)
        tileCount.textContent = "1 favorite site";
    else
        tileCount.textContent = `${elements.length} favorite sites`;
}

searchForm.addEventListener("submit", event => {
    event.preventDefault();

    const query = searchInput.value.trim();
    if (!query || !is_safe_search_url(searchUrl))
        return;

    window.location.href = searchUrl.split("%s").join(encodeURIComponent(query));
});

document.addEventListener("WebUIMessage", event => {
    if (event.detail.name === "loadStartPage")
        load_start_page(event.detail.data);
});

if (typeof ladybird !== "undefined")
    ladybird.sendMessage("loadStartPage");
