#ifndef CONSOLE_DRV_H
#define CONSOLE_DRV_H

#include <kernel.h>

/* Export the App descriptor so distro manifests can mount the console driver. */
bmx_app_extern(CONSOLE_DRV);

/* Send a plain NUL-terminated message to the Nocash console. */
void console_drv_write(const char *message);

/* Format a bounded message and send it to the Nocash console. */
void console_drv_printf(const char *fmt, ...);

#endif
