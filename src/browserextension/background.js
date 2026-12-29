// SPDX-License-Identifier: GPL-3.0-or-later

// Hands links, media and, when Plasma Opus asks for them, the browser's own
// downloads to Plasma Opus's Downloads through its native messaging host. The
// browser keeps a download whenever Plasma Opus can't be reached.

"use strict";

const api = globalThis.browser ?? globalThis.chrome;
const host = "org.kde.opusfilemanager.downloads";
const menu = "opus-fm-download";
// Downloads handed back to the browser, which must not be taken over again.
const handBack = new Set();

function baseName(path) {
    return (path || "").split(/[\\/]/).pop();
}

function send(message) {
    return api.runtime.sendNativeMessage(host, message);
}

async function cookieHeader(url) {
    try {
        const cookies = await api.cookies.getAll({ url });
        return cookies.map((cookie) => `${cookie.name}=${cookie.value}`).join("; ");
    } catch (error) {
        return "";
    }
}

async function handOver(links) {
    try {
        const answer = await send({ type: "download", links });
        if (!answer || !answer.ok) {
            console.warn("Plasma Opus didn't take the download:", answer && answer.error);
            return false;
        }
        return true;
    } catch (error) {
        console.warn("Plasma Opus can't be reached:", error);
        return false;
    }
}

api.runtime.onInstalled.addListener(async () => {
    await api.contextMenus.removeAll();
    api.contextMenus.create({
        id: menu,
        title: "Download with Plasma Opus",
        contexts: ["link", "image", "audio", "video", "page"],
    });
});

api.contextMenus.onClicked.addListener(async (info, tab) => {
    if (info.menuItemId !== menu) {
        return;
    }
    const url = info.linkUrl || info.srcUrl || info.pageUrl;
    if (!url) {
        return;
    }
    // Private windows' cookies stay in the browser.
    const privateWindow = Boolean(tab && tab.incognito);
    await handOver([
        {
            url,
            referrer: info.pageUrl || "",
            cookie: privateWindow ? "" : await cookieHeader(url),
            userAgent: navigator.userAgent,
        },
    ]);
});

api.downloads.onCreated.addListener(async (item) => {
    const url = item.finalUrl || item.url;
    if (handBack.delete(url) || item.incognito || !/^(https?|ftp):/i.test(url)) {
        return;
    }
    let answer;
    try {
        answer = await send({
            type: "shouldTakeOver",
            url,
            filename: baseName(item.filename),
            mime: item.mime || "",
            size: item.totalBytes > 0 ? item.totalBytes : -1,
            referrer: item.referrer || "",
        });
    } catch (error) {
        // Without the host, the browser keeps its download.
        return;
    }
    if (!answer || !answer.takeOver) {
        return;
    }
    try {
        await api.downloads.cancel(item.id);
        await api.downloads.erase({ id: item.id });
    } catch (error) {
        // A download that already finished stays in the browser.
        return;
    }
    const taken = await handOver([
        {
            url,
            filename: baseName(item.filename),
            referrer: item.referrer || "",
            cookie: await cookieHeader(url),
            userAgent: navigator.userAgent,
        },
    ]);
    if (!taken) {
        handBack.add(url);
        try {
            await api.downloads.download({ url });
        } catch (error) {
            handBack.delete(url);
        }
    }
});
