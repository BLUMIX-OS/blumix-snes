#define APP CONSOLE_MESSAGE_APP

#include <kernel.h>
#include <console_drv.h>

#include "distro_signals.h"
#include "message_app.h"

static u8 boot_message_sent = 0;

bmx_enter(app_enter)
{
	signal_emit(CONSOLE_BOOT_SIGNAL, 1);
}

bmx_trigger(CONSOLE_BOOT_SIGNAL, 1, tick, app_boot)
{
	signal_clear(CONSOLE_BOOT_SIGNAL);
	if (!boot_message_sent)
	{
		boot_message_sent = 1;
		console_drv_printf("BLUMIX HEADLESS READY\n");
	}
}

bmx_register_triggers(bmx_trig(app_boot));

#include <kernel_end.h>
