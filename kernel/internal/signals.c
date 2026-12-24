#ifndef SIGNALS_C
#define SIGNALS_C

#include <snes.h>
#include <kernel/types.h>

extern const BmxSystemManifest _bmx_manifest;

void signal_emit(u16 signal_id, u16 value) {
    if (signal_id < _bmx_manifest.signal_count) {
        _bmx_manifest.signal_bus[signal_id] = value;
    }
}

u16 signal_get(u16 signal_id) {
    if (signal_id < _bmx_manifest.signal_count) {
        return _bmx_manifest.signal_bus[signal_id];
    }
    return 0;
}

void signal_clear(u16 signal_id) {
    if (signal_id < _bmx_manifest.signal_count) {
        _bmx_manifest.signal_bus[signal_id] = 0;
    }
}

static void _bmx_signals_clear_all(void) {
    u16 i;
    u16 count = _bmx_manifest.signal_count;
    u16 *bus = _bmx_manifest.signal_bus;
    const u16 *init = _bmx_manifest.signal_init;

    if (init != NULL) {
        for (i = 0; i < count; i++) {
            bus[i] = init[i];
        }
    } else {
        for (i = 0; i < count; i++) {
            bus[i] = 0;
        }
    }
}

static void _bmx_signals_dispatch_app(const BmxAppDesc *app, u8 current_moment) {
    const BmxSignalHook *hook = app->signals;
    u16 *bus = _bmx_manifest.signal_bus;
    u16 count = _bmx_manifest.signal_count;
    BmxFunc hfunc;

    if (!hook) return;

    while ((hfunc = hook->func) != NULL) {
        if (hook->moment == current_moment) {
            u16 sig = hook->signal_id;
            if (sig < count) {
                u16 current_val = bus[sig];
                if (current_val != 0) {
                    u16 hexpected_value = hook->expected_value;
                    if (current_val == hexpected_value || hexpected_value == ANY_VALUE) {
                        hfunc();
                    }
                }
            }
        }
        ++hook;
    }
}

#endif
