# console_drv

`console_drv` is a Blumix library that is also an App. It wraps PVSnesLib's
`consoleNocashMessage()` in a driver with a bounded formatter and provides a
simple way for Apps and distros to emit SNES console debug messages. In
headless test mode, [`scripts/headless.lua`](../testing.md) captures those
messages from the emulator's debug register.

## Files

- `libs/console_drv/console_drv.c` — App implementation and bounded formatting.
- `libs/console_drv/console_drv.mk` — library build fragment.
- `libs/console_drv/include/console_drv.h` — public header.

The library is selected with `LIBS := console_drv` (or added to an existing
`LIBS` list). Its public include directory is added to the compiler search
path, and the implemented library is built as `bin/libs/console_drv.obj` and
linked as a normal object under `[objects]`.

## Public API

Include `<console_drv.h>`:

```c
#include <kernel.h>
#include <console_drv.h>

bmx_app_extern(CONSOLE_DRV);
```

The header provides:

- `bmx_app_extern(CONSOLE_DRV);` — declares the `const BmxAppDesc` descriptor.
  Mount it in a session with `bmx_app_ref(CONSOLE_DRV)` like any other App.
- `void console_drv_write(const char *message);` — writes a NUL-terminated
  message string through the console debug driver.
- `void console_drv_printf(const char *fmt, ...);` — formats arguments into a
  bounded static buffer and forwards the result to PVSnesLib's
  `consoleNocashMessage()`. Output longer than the buffer capacity is limited
  to the bounded buffer.

Message output is line-oriented for the headless harness; terminate messages
with `\n` to produce a complete line that the headless runner can print and
stop on.

## Using console_drv in an App

Mount the `CONSOLE_DRV` App in the session so it is part of the system
composition, then call the public functions from an App:

```c
/* In an App source. */
#define APP HELLO_APP
#include <kernel.h>
#include "distro_signals.h"
#include <console_drv.h>

static u8 announced = 0;

bmx_enter(hello_enter) {
    console_drv_write("Hello from Blumix\n");
}

bmx_tick(hello_tick) {
    if (!announced) {
        console_drv_printf("hello tick: %u\n", (u16)signal_get(SIG_READY));
        announced = 1;
    }
}

#include <kernel_end.h>
```

Mount both the App and `console_drv` in a session in the distro manifest:

```c
#include <kernel.h>
#include "distro_signals.h"
#include "hello_app.h"
#include <console_drv.h>

bmx_signals_init(0);

enum { BOOT_SESSION };
bmx_session(BOOT_SESSION, bmx_app_ref(CONSOLE_DRV), bmx_app_ref(HELLO_APP));
bmx_entry_session(BOOT_SESSION);
bmx_register_sessions(bmx_session_ref(BOOT_SESSION));

#include <kernel_end.h>
```

The `console_drv` App can be placed anywhere in the session list. Mounting its
descriptor with `bmx_app_ref(CONSOLE_DRV)` ensures the App is part of the
session, while its public functions are available to the distro and other
Apps.

## PVSnesLib naming and `$21FC`

The real PVSnesLib function in `<snes/console.h>` (pulled in by `<snes.h>`) is:

```c
consoleNocashMessage(char *fmt, ...);
```

It is **not** named `consoleDebugNoCashMessage`. `consoleNocashMessage()`
writes formatted bytes to the no$sns/Mesen debug register `$21FC`.
`console_drv_printf()` is a bounded wrapper around that function, so the
register bytes and formatting behavior are those of PVSnesLib's console
output.

MesenCE 2.2.1 does not implement `$21FC` natively. For headless runs,
`scripts/headless.lua` installs an `emu.addMemoryCallback(...)` write callback
on `$21FC`, decodes newline-terminated console output, prints it, and calls
`emu.stop(0)` after a complete message line or a bounded frame fallback. See
[Testing](../testing.md) for the exact runner command.

## Example

`examples/console-headless-message/` is a portable standalone example that
selects `LIBS := console_drv` and emits a console debug message in headless
mode. From the repository root:

```sh
make run_console-headless-message
make run-headless_console-headless-message
```

The headless target prints the decoded console message and stops MesenCE via
`scripts/headless.lua`. The example Makefile has no repository-relative
`BLUMIX_HOME`/`PVSNESLIB_HOME` defaults, so a standalone copy requires setting
`BLUMIX_HOME` and either `PVSNESLIB_HOME` or PVSnesLib under
`BLUMIX_HOME/pvsneslib`.
