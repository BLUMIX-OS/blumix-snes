# Sessions

Sessions are where a Blumix application starts and how it is composed. A
session is a named list of Apps that are mounted together; only the Apps in the
active session run. The distro does not implement `main()`: it declares its
sessions in a ROM-resident `BmxSystemManifest` and chooses one as the entry
session. The kernel's `main()` reads that manifest, mounts the entry session,
and runs the frame loop.

This page explains the session model using
[`examples/console-headless-message/src/main.c`](../examples/console-headless-message/src/main.c)
as the reference and shows how to register multiple Apps and sessions.

## How the example starts the application

The example's distro composition is:

```c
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
```

Each part has a specific role:

- `bmx_signals_init(...)` defines the initial value of every shared signal. The
  example has one signal (`CONSOLE_BOOT_SIGNAL` from `distro_signals.h`) and
  initializes it to `0`. The number of values must match the signals declared
  with `bmx_signals_enum(...)`.
- The `enum` gives each session a compact numeric ID. IDs must be contiguous
  starting at `0` (see [Registering multiple sessions](#registering-multiple-sessions)).
- `bmx_session(NAME, ...)` declares the Apps mounted in that session. Each App
  is referenced with `bmx_app_ref(APP_NAME)`, which points to the descriptor
  exported by `bmx_app_extern(APP_NAME)` in the App's public header.
- `bmx_entry_session(NAME)` selects the session mounted when the kernel starts.
- `bmx_register_sessions(...)` registers the session tables in ID order. It
  must be called once in the manifest.
- `#include <kernel_end.h>` without `#define APP` emits the
  `BmxSystemManifest`. Distro composition files must not define `main()`.

At startup the kernel runs the optional manifest start hook, applies the entry
session (running each App's `bmx_enter` hook with the screen blanked), turns
the screen on, and enters the frame loop. From then on the active session's
Apps receive the scheduler phases (`tick`, `prevblank`, `vblank`), triggers,
and scanline callbacks.

## Registering Apps

Any module with a `BmxAppDesc` descriptor can be mounted, including libraries
under `libs/`.

1. Make the App descriptor visible in a header with `bmx_app_extern`:

   ```c
   #ifndef MENU_APP_H
   #define MENU_APP_H

   #include <kernel.h>

   bmx_app_extern(MENU_APP);

   #endif
   ```

2. Include that header in the distro manifest and add `bmx_app_ref(MENU_APP)`
   to a session:

   ```c
   #include <kernel.h>
   #include "menu_app.h"
   #include "hud_app.h"
   #include <console_drv.h>

   bmx_signals_init(0);

   enum
   {
       MENU_SESSION
   };

   bmx_session(MENU_SESSION,
               bmx_app_ref(MENU_APP),
               bmx_app_ref(HUD_APP),
               bmx_app_ref(CONSOLE_DRV));

   bmx_entry_session(MENU_SESSION);
   bmx_register_sessions(bmx_session_ref(MENU_SESSION));

   #include <kernel_end.h>
   ```

3. Libraries are Apps too. For example, using `console_drv` requires both
   adding `LIBS := console_drv` to the distro Makefile (so
   `bin/libs/console_drv.obj` is compiled and linked) and mounting
   `bmx_app_ref(CONSOLE_DRV)` in the session. See the
   [console_drv documentation](libs/console_drv.md).

Apps in a session run in the order listed in `bmx_session(...)`. That order
applies to lifecycle hooks, triggers, and scanline collection. Do not list the
same App descriptor twice in one session.

## Registering multiple sessions

A distro can define as many sessions as it needs, for example boot, menu, and
gameplay. Declare a contiguous enum of IDs, declare each session with
`bmx_session`, set the entry session, and register every session in the same
order as the IDs:

```c
#include <kernel.h>
#include "distro_signals.h"
#include "boot_app.h"
#include "menu_app.h"
#include "game_app.h"
#include "hud_app.h"
#include <console_drv.h>

bmx_signals_init(0, 0, 0);

enum
{
    BOOT_SESSION = 0,
    MENU_SESSION,
    GAME_SESSION
};

bmx_session(BOOT_SESSION,
            bmx_app_ref(BOOT_APP),
            bmx_app_ref(CONSOLE_DRV));

bmx_session(MENU_SESSION,
            bmx_app_ref(MENU_APP),
            bmx_app_ref(CONSOLE_DRV));

bmx_session(GAME_SESSION,
            bmx_app_ref(GAME_APP),
            bmx_app_ref(HUD_APP),
            bmx_app_ref(CONSOLE_DRV));

bmx_entry_session(BOOT_SESSION);

bmx_register_sessions(
    bmx_session_ref(BOOT_SESSION),
    bmx_session_ref(MENU_SESSION),
    bmx_session_ref(GAME_SESSION));

#include <kernel_end.h>
```

Important rules:

- Session IDs must be contiguous and start at `0`. The kernel uses the session
  ID directly as an index into the registered session table. Do not skip
  values or reorder the `bmx_register_sessions(...)` entries relative to the
  enum.
- `SESSION_NONE` (`0xFF`) is reserved by the kernel; valid session IDs are
  `0` through `254`.
- `bmx_register_sessions(...)` must appear exactly once in the manifest. It
  also allocates the scanline queue/order storage described by
  `BMX_MAX_SCANLINES`.
- An App can appear in several sessions (for example `CONSOLE_DRV` above).
  When switching between sessions that both mount it, the shared App stays
  mounted and its `bmx_enter`/`bmx_exit` hooks are not called again.
- The entry session must be one of the registered sessions.

## Switching sessions

Request a transition with `session_switch(id)` from any App hook or trigger:

```c
bmx_trigger(MENU_START, 1, tick, on_menu_start)
{
    signal_clear(MENU_START);
    session_switch(GAME_SESSION);
}
```

`session_switch` records the request; it does not switch immediately. The
kernel applies a pending transition after the VBlank phase and before deferred
calls and `tick` processing. If several switches are requested before the
transition point, the last request wins.

Apply order during a transition:

1. Outgoing Apps that are not in the incoming session run their `bmx_exit`
   hooks, in the outgoing session's list order.
2. The signal bus is reset to the values from `bmx_signals_init(...)` and
   queued deferred calls are cleared.
3. The active session ID is updated and the scanline queue is rebuilt for the
   incoming session's Apps.
4. Incoming Apps that were not in the outgoing session are mounted in list
   order: the screen is blanked, their `bmx_enter` hooks run, and the screen is
   turned back on.

Because signals and deferred calls are reset on a transition, initialize
session-specific signal state from `bmx_enter` when the new session mounts
rather than relying on values left over from the previous session. Switching
to the current session ID is a no-op.

Use `session_current()` to read the active session ID. It returns
`SESSION_NONE` before the entry session is mounted and after the active
session is unmounted during shutdown.

## Shutdown

`kernel_shutdown()` requests termination of the frame loop. The kernel then
unmounts the active session (running its `bmx_exit` hooks), resets the signal
bus, and invokes the manifest's optional `bmx_close` hook. The manifest can
declare `bmx_start` and `bmx_close` hooks alongside the session declarations;
both are optional and run outside any active session.

## Checklist

- The distro manifest includes `<kernel.h>`, shared signal and App headers,
  and ends with `<kernel_end.h>` without defining `main()`.
- Signal IDs come from a shared header (for example `distro_signals.h`), and
  `bmx_signals_init(...)` supplies one initial value per signal.
- Each App header declares `bmx_app_extern(APP_NAME)`; each session lists it
  with `bmx_app_ref(APP_NAME)`.
- All session IDs form a contiguous enum starting at `0`; every declared
  session is passed to `bmx_register_sessions(...)` in ID order.
- Exactly one `bmx_entry_session(...)` selects the starting session.
- Libraries used by the Apps are mounted with `bmx_app_ref(...)` and selected
  with `LIBS` in the Makefile.

See [Apps](apps.md) for the App structure and hooks, [Architecture](architecture.md)
for the scheduler and signal/trigger details, and [Build](build.md) for how the
manifest is compiled and linked.
