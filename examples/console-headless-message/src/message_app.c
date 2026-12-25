#define APP CONSOLE_MESSAGE_APP
#include <kernel.h>
#include "distro_signals.h"
#include "message_app.h"
#include <console_drv.h>

static u8 boot_message_sent = 0;

bmx_enter(app_enter)
{
	signal_emit(CONSOLE_BOOT_SIGNAL, 1);
}

void app_boot(void)
{
	signal_clear(CONSOLE_BOOT_SIGNAL);
	if (!boot_message_sent)
	{
		boot_message_sent = 1;
		console_drv_printf("BLUMIX HEADLESS READY\n");
	}
}

/* 816-tcc cannot use bmx_trig(app_boot) as an array element initializer, so
   pass the single trigger descriptor inline. */
bmx_register_triggers(
	{CONSOLE_BOOT_SIGNAL, 1, tick, 0, app_boot, {0, 0, 0, 0, 0, 0}});

#include <kernel_end.h>
