// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

#include <mpv/client.h>
#include <mpv/render.h>

/**
 * libmpv, loaded the first time playback through mpv starts rather than when
 * Plasma Opus starts (#478).
 *
 * Linking libmpv made the dynamic loader map it and the hundreds of libraries
 * it depends on before main(), the largest single part of the time to an
 * interactive window; see docs/development/performance.md. Only its headers
 * are used at build time, and every call goes through api().
 */
namespace MpvLibrary
{
/// The libmpv functions Plasma Opus uses.
struct Api {
    decltype(&mpv_create) create = nullptr;
    decltype(&mpv_initialize) initialize = nullptr;
    decltype(&mpv_terminate_destroy) terminateDestroy = nullptr;
    decltype(&mpv_error_string) errorString = nullptr;
    decltype(&mpv_set_option_string) setOptionString = nullptr;
    decltype(&mpv_set_property) setProperty = nullptr;
    decltype(&mpv_set_property_string) setPropertyString = nullptr;
    decltype(&mpv_observe_property) observeProperty = nullptr;
    decltype(&mpv_command_async) commandAsync = nullptr;
    decltype(&mpv_wait_event) waitEvent = nullptr;
    decltype(&mpv_set_wakeup_callback) setWakeupCallback = nullptr;
    decltype(&mpv_render_context_create) renderContextCreate = nullptr;
    decltype(&mpv_render_context_set_update_callback) renderContextSetUpdateCallback = nullptr;
    decltype(&mpv_render_context_render) renderContextRender = nullptr;
    decltype(&mpv_render_context_free) renderContextFree = nullptr;
};

/**
 * Loads libmpv with the major version Plasma Opus was built against, once.
 * @returns its functions, or nullptr when it or one of them can't be loaded
 */
const Api *api();

/// Whether api() has been called, so libmpv was loaded or failed to load.
bool loadAttempted();

/// Why api() returned nullptr; empty when it didn't.
QString errorString();
}
