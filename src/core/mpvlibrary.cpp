// SPDX-License-Identifier: GPL-3.0-or-later

#include "mpvlibrary.h"

#include <KLocalizedString>

#include <QLibrary>

#include <atomic>

namespace MpvLibrary
{
namespace
{
std::atomic_bool s_attempted = false;

struct Loaded {
    Api api;
    bool valid = false;
    QString error;
};

template<typename Function>
bool resolve(QLibrary &library, const char *name, Function &function, QString &error)
{
    function = reinterpret_cast<Function>(library.resolve(name));
    if (!function && error.isEmpty()) {
        error = i18nc("@info %1 is a function name", "libmpv has no %1", QString::fromLatin1(name));
    }
    return function;
}

Loaded load()
{
    Loaded loaded;
    // The same major version as the headers, so the functions' types match.
    // The library is never unloaded: players and render contexts can outlive
    // any one owner until the app quits.
    auto *library = new QLibrary(QStringLiteral("mpv"), int(MPV_CLIENT_API_VERSION >> 16));
    if (!library->load()) {
        loaded.error = i18nc("@info %1 is an error message", "libmpv could not be loaded: %1", library->errorString());
        delete library;
        return loaded;
    }
    Api &api = loaded.api;
    bool resolved = true;
    resolved &= resolve(*library, "mpv_create", api.create, loaded.error);
    resolved &= resolve(*library, "mpv_initialize", api.initialize, loaded.error);
    resolved &= resolve(*library, "mpv_terminate_destroy", api.terminateDestroy, loaded.error);
    resolved &= resolve(*library, "mpv_error_string", api.errorString, loaded.error);
    resolved &= resolve(*library, "mpv_set_option_string", api.setOptionString, loaded.error);
    resolved &= resolve(*library, "mpv_set_property", api.setProperty, loaded.error);
    resolved &= resolve(*library, "mpv_set_property_string", api.setPropertyString, loaded.error);
    resolved &= resolve(*library, "mpv_observe_property", api.observeProperty, loaded.error);
    resolved &= resolve(*library, "mpv_command_async", api.commandAsync, loaded.error);
    resolved &= resolve(*library, "mpv_wait_event", api.waitEvent, loaded.error);
    resolved &= resolve(*library, "mpv_set_wakeup_callback", api.setWakeupCallback, loaded.error);
    resolved &= resolve(*library, "mpv_render_context_create", api.renderContextCreate, loaded.error);
    resolved &= resolve(*library, "mpv_render_context_set_update_callback", api.renderContextSetUpdateCallback, loaded.error);
    resolved &= resolve(*library, "mpv_render_context_render", api.renderContextRender, loaded.error);
    resolved &= resolve(*library, "mpv_render_context_free", api.renderContextFree, loaded.error);
    loaded.valid = resolved;
    return loaded;
}

const Loaded &loaded()
{
    static const Loaded instance = [] {
        Loaded result = load();
        s_attempted = true;
        return result;
    }();
    return instance;
}
}

const Api *api()
{
    const Loaded &current = loaded();
    return current.valid ? &current.api : nullptr;
}

bool loadAttempted()
{
    return s_attempted;
}

QString errorString()
{
    return loaded().error;
}
}
