#ifndef TRIGGERS_C
#define TRIGGERS_C

#include <snes.h>
#include <kernel/types.h>

static void _bmx_triggers_run_app_moment(const BmxAppDesc *app, u8 moment) {
    if (!app) return;

    _bmx_signals_dispatch_app(app, moment);

    if (moment < BMX_PHASE_COUNT && app->hooks[moment] != NULL) {
        app->hooks[moment]();
    }
}

static void _bmx_triggers_run_session_moment(u8 moment) {
    const BmxAppDesc * const *apps = _bmx_session_active_apps();
    const BmxAppDesc *app;

    if (!apps) return;

    while ((app = *apps) != NULL) {
        _bmx_triggers_run_app_moment(app, moment);
        ++apps;
    }
}

#endif
