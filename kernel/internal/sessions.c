#ifndef SESSIONS_C
#define SESSIONS_C

#include <snes.h>
#include <kernel/types.h>

extern const BmxSystemManifest _bmx_manifest;

static u8 _bmx_current_session = SESSION_NONE;
static u8 _bmx_next_session    = SESSION_NONE;

void session_switch(u8 session_id) {
    _bmx_next_session = session_id;
}

u8 session_current(void) {
    return _bmx_current_session;
}

static const BmxAppDesc * const *_bmx_session_active_apps(void) {
    if (_bmx_current_session == SESSION_NONE) return NULL;
    return _bmx_manifest.sessions[_bmx_current_session];
}

static void _bmx_session_apply_pending(void) {
    const BmxAppDesc * const *old_apps = NULL;
    const BmxAppDesc * const *new_apps = NULL;
    const BmxAppDesc * const *iter;

    if (_bmx_next_session == _bmx_current_session) {
        return;
    }

    if (_bmx_current_session != SESSION_NONE) {
        old_apps = _bmx_manifest.sessions[_bmx_current_session];
    }

    if (_bmx_next_session != SESSION_NONE) {
        new_apps = _bmx_manifest.sessions[_bmx_next_session];
    }

    if (old_apps) {
        iter = old_apps;
        while (*iter != NULL) {
            if (!_bmx_app_in_list(*iter, new_apps)) {
                _bmx_triggers_run_app_moment(*iter, BMX_MOMENT_EXIT);
            }
            ++iter;
        }
    }

    _bmx_signals_clear_all();
    _bmx_calls_clear();

    _bmx_current_session = _bmx_next_session;
    _bmx_scanlines_rebuild();

    if (new_apps) {
        setScreenOff();
        iter = new_apps;
        while (*iter != NULL) {
            if (!_bmx_app_in_list(*iter, old_apps)) {
                _bmx_triggers_run_app_moment(*iter, BMX_MOMENT_ENTER);
            }
            ++iter;
        }
        setScreenOn();
    }
}

#endif
