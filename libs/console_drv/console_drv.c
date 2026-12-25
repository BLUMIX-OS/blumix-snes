#define APP CONSOLE_DRV
#include <kernel.h>
#include <console_drv.h>
#include <stdarg.h>
#include <stdio.h>

void console_drv_write(const char *message)
{
	consoleNocashMessage("%s", (char *)message);
}

void console_drv_printf(const char *fmt, ...)
{
	static char buffer[128];
	va_list args;

	va_start(args, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	va_end(args);
	consoleNocashMessage("%s", (char *)buffer);
}

#include <kernel_end.h>
