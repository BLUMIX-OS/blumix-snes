#include <snes.h>
#include <kernel/types.h>

#include "internal/signals.c"
#include "internal/apps.c"
#include "internal/calls.c"

static const BmxAppDesc *const *_bmx_session_active_apps(void);

#include "internal/triggers.c"
#include "internal/scanlines.c"
#include "internal/sessions.c"
#include "internal/scheduler.c"

int main(void)
{
	BMX_SCHEDULER_RUN();
	return 0;
}
