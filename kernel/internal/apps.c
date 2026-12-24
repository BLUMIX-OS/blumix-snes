#ifndef APPS_C
#define APPS_C

#include <snes.h>
#include <kernel/types.h>

static u8 _bmx_app_in_list(const BmxAppDesc *target, const BmxAppDesc * const *session_apps) {
    if (!session_apps) return 0;

    while (*session_apps != NULL) {
        if (*session_apps == target) {
            return 1;
        }
        ++session_apps;
    }
    return 0;
}

#endif
