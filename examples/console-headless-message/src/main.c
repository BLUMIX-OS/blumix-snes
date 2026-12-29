#include <kernel.h>
#include "distro_signals.h"
#include "message_app.h"
#include <console_drv.h>

bmx_signals_init(0);

enum
{
	CONSOLE_SESSION
};

bmx_session(CONSOLE_SESSION, bmx_app_ref(CONSOLE_MESSAGE_APP), bmx_app_ref(CONSOLE_DRV));
bmx_entry_session(CONSOLE_SESSION);
bmx_register_sessions(bmx_session_ref(CONSOLE_SESSION));

#include <kernel_end.h>
