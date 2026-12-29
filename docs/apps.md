# Apps

Every module mounted in a session is an App, including libraries under
`libs/`. An App keeps its internal state `static`, includes a shared signal
header from the distro, defines at most one hook of each lifecycle kind
(auto-registered through `<kernel_end.h>`), and registers any triggers or
scanline callbacks it declares.

## App template

```c
#define APP TERMINAL_DRV
#include <kernel.h>
#include "distro_signals.h"

static u8 rx_ready = 0;

bmx_enter(drv_init) {
    /* Runs when a session mounts this App (screen is in Force Blank). */
}

bmx_tick(drv_tick) {
    /* Main logic loop (60 FPS). */
    if (rx_ready) {
        signal_emit(SIG_RX_DATA, 1);
    }
}

bmx_prevblank(drv_prep_gfx) {
    /* Prepare WRAM buffers (OAM, HDMA tables, DMA queues). */
}

bmx_vblank(drv_vblank) {
    /* Fast VRAM/CGRAM DMA transfers during VBlank. */
}

bmx_exit(drv_cleanup) {
    /* Runs when a session unmounts this App. */
}

/* Reactive triggers: moment is enter, exit, tick, prevblank or vblank.
   Value 0 means inactive/cleared; ANY_VALUE (0xFFFF) matches any
   non-zero value. */
bmx_trigger(SIG_TX_FLUSH, 1, vblank, on_tx_flush) {
    signal_clear(SIG_TX_FLUSH);
}

/* Scanline IRQ hooks are sorted automatically per session. */
bmx_scanline(40, on_line_40) {
}

bmx_trigger_scanline(SIG_HUD_ACTIVE, 1, 180, on_line_180_hud) {
    /* Runs at scanline 180 only when SIG_HUD_ACTIVE == 1. */
}

/* Required only if the App defines triggers or scanlines. */
bmx_register_triggers(
    bmx_trig(on_tx_flush),
    bmx_trig(on_line_180_hud)
);

bmx_register_scanlines(
    bmx_scn(on_line_40)
);

#include <kernel_end.h>
```

Each hook kind is optional, but an App may define at most one of each:
`bmx_enter`, `bmx_exit`, `bmx_tick`, `bmx_prevblank`, and `bmx_vblank`.
The final `<kernel_end.h>` emits the `BmxAppDesc` descriptor, which allows the
App to be compiled independently of a particular session or distro.

## Lifecycle hooks

| Hook | When it runs | Typical use |
| --- | --- | --- |
| `bmx_enter` | When a session mounts the App (screen is in Force Blank). | Initialize driver state and hardware. |
| `bmx_exit` | When a session unmounts the App. | Clean up driver/session state. |
| `bmx_tick` | Once per frame in the tick phase (60 FPS). | Main logic and state updates. |
| `bmx_prevblank` | Before VBlank. | Prepare WRAM buffers such as OAM, HDMA tables, and DMA queues. |
| `bmx_vblank` | During VBlank. | Fast VRAM/CGRAM DMA transfers. |

## App headers and public APIs

An App header exports its descriptor so a distro manifest can mount it, and
may declare public functions the App/driver provides:

```c
#ifndef SHELL_UI_H
#define SHELL_UI_H

#include <kernel.h>

/* Exposes the const BmxAppDesc descriptor for main.c to mount. */
bmx_app_extern(SHELL_UI);

/* Optional public functions this App/driver provides. */
void shell_clear_screen(void);

#endif
```

The App source includes its own header after `<kernel.h>`:

```c
#define APP SHELL_UI
#include <kernel.h>
#include "shell_ui.h"

bmx_enter(shell_init) {
}

bmx_tick(shell_update) {
}

#include <kernel_end.h>
```

`bmx_app_extern(NAME)` declares the App descriptor; `bmx_app_ref(NAME)` yields
a pointer to it for use in a distro manifest or session composition.

## Triggers and scanlines

- `bmx_trigger(SIG, VAL, MOMENT, FUNC)` declares a reactive trigger for a
  signal value at `enter`, `exit`, `tick`, `prevblank`, or `vblank`.
- `bmx_scanline(LINE, FUNC)` declares an unconditional scanline callback.
- `bmx_trigger_scanline(SIG, VAL, LINE, FUNC)` declares a conditional
  scanline callback that runs only when the signal matches.

Signal value `0` is the inactive/cleared value; `ANY_VALUE` (`0xFFFF`) matches
any non-zero value. Triggers and scanline callbacks must be listed in
`bmx_register_triggers(bmx_trig(...), ...)` and
`bmx_register_scanlines(bmx_scn(...), ...)`. Those registration blocks are
required only when the App defines triggers or scanline callbacks. Pass the
trigger descriptor to `bmx_register_triggers(...)` with `bmx_trig(FUNC)`; see
[Signals](signals.md). Scanline hooks are sorted automatically per session and
capped by `BMX_MAX_SCANLINES` (16 by default).

## Shared signals

Put shared signal IDs in a distro header such as `distro_signals.h` and include
it from both the manifest and its Apps. The header can declare IDs with
`bmx_signals_enum(...)`; the manifest supplies their initial values with
`bmx_signals_init(...)` and the kernel allocates the WRAM signal bus. Apps only
emit, read, and clear signal values through the active session's signal bus.
See [Signals](signals.md) for the full IPC and trigger guide.

## Distro composition

A distro source creates the `BmxSystemManifest` and does not implement
`main()`. This is where the application starts: the entry session mounts its
Apps and runs their `bmx_enter` hooks. See [Sessions](sessions.md) for a full
walkthrough, registering multiple Apps and sessions, and switching sessions.

```c
#include <kernel.h>
#include "distro_signals.h"
#include "demo_app.h"
#include <console_drv.h>

bmx_signals_init(0);

enum { DEMO_SESSION };
bmx_session(DEMO_SESSION, bmx_app_ref(DEMO_APP), bmx_app_ref(CONSOLE_DRV));
bmx_entry_session(DEMO_SESSION);
bmx_register_sessions(bmx_session_ref(DEMO_SESSION));

bmx_start(on_start) {
    /* Optional one-time setup before the entry session mounts. */
}

#include <kernel_end.h>
```

The session lists Apps with `bmx_app_ref(NAME)` (declared in their headers with
`bmx_app_extern(NAME)`). A distro initializes the shared signal bus, registers
its sessions and entry session, and may define `bmx_start` and `bmx_close`
kernel hooks. Ending with `<kernel_end.h>` without `APP` defined emits the
`BmxSystemManifest`; defining `APP` instead emits an App descriptor.

## Libraries are Apps

Libraries under `libs/` use the same `#define APP`, shared header,
`bmx_app_extern(NAME)`, and `<kernel_end.h>` structure. They are mounted with
`bmx_app_ref(NAME)` like any other App and can expose public C functions for
the distro or other Apps to call. See [console_drv](libs/console_drv.md) for an
example of a library that is also an App.
