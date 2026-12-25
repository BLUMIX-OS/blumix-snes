# Signals

Signals are Blumix's internal IPC mechanism for Apps in a session. A signal is
a 16-bit value in a shared WRAM bus that any App in the active session can
read or write. Apps use signals to notify each other of commands, completion,
and UI or driver state, and to drive reactive triggers and conditional
scanline callbacks.

Signals are level-based state, not queued messages: the bus stores only the
current value of each signal. If several producers raise the same signal before
a consumer handles it, the consumer observes the latest value, not one event
per producer.

## Declaring signals and initial values

Signal IDs are declared once in a shared header included by the manifest and
by every App that uses them, normally `distro_signals.h`:

```c
#ifndef DISTRO_SIGNALS_H
#define DISTRO_SIGNALS_H

#include <kernel.h>

bmx_signals_enum(
    SIG_PLAYER_READY,
    SIG_TX_DONE,
    SIG_HUD_ACTIVE);

#endif
```

`bmx_signals_enum(...)` creates a contiguous enum from `0` to
`BMX_SIGNAL_COUNT - 1`; these constants are the signal IDs.

The distro manifest supplies their initial values with `bmx_signals_init(...)`
and defines the WRAM bus and ROM initial-value table:

```c
#include <kernel.h>
#include "distro_signals.h"
#include "player_app.h"
#include "console_drv.h"

bmx_signals_init(0, 0, 0);

enum
{
    GAMEPLAY_SESSION
};

bmx_session(GAMEPLAY_SESSION,
            bmx_app_ref(PLAYER_APP),
            bmx_app_ref(CONSOLE_DRV));
bmx_entry_session(GAMEPLAY_SESSION);
bmx_register_sessions(bmx_session_ref(GAMEPLAY_SESSION));

#include <kernel_end.h>
```

Provide one initializer per signal. The kernel loads these values into the
signal bus at startup and again every time the active session changes. See
[Sessions](sessions.md) for the manifest rules.

Do not initialize signals from `bmx_start`: the entry session transition resets
the bus after the start hook runs. Use `bmx_signals_init(...)` for initial
values, or emit signals from an App's `bmx_enter` hook after the session has
mounted.

## Reading and writing signals

Include `<kernel.h>` (and the shared signal header) and use:

| Function | Behavior |
| --- | --- |
| `signal_emit(id, value)` | Set signal `id` to `value`. Out-of-range IDs are ignored. |
| `signal_get(id)` | Read the current value of `id`; out-of-range IDs return `0`. |
| `signal_clear(id)` | Set signal `id` to `0`. |

Value `0` means inactive/cleared. Internally, `ANY_VALUE` (`0xFFFF`) is used
as a wildcard in trigger expectations, so avoid using `0xFFFF` as a literal
payload value; values `1` through `0xFFFE` are safe for application data.
Because IDs are validated against `BMX_SIGNAL_COUNT`, always use the constants
from the shared header rather than raw numbers.

## Signals as IPC between Apps

A typical command/handshake pattern uses one signal for a request and another
for completion. The producer emits the request and clears it when done; the
consumer reacts and emits completion:

```c
/* Producer App. */
static u8 job_ready = 0;

bmx_tick(producer_tick)
{
    if (job_ready) {
        job_ready = 0;
        signal_emit(SIG_TX_REQUEST, 1);
    }
}

/* Consumer App. */
bmx_trigger(SIG_TX_REQUEST, 1, tick, on_tx_request)
{
    signal_clear(SIG_TX_REQUEST);
    /* Perform the work, possibly across frames. */
    signal_emit(SIG_TX_DONE, 1);
}
```

The consumer can also poll the bus instead of using a trigger:

```c
bmx_tick(consumer_tick)
{
    if (signal_get(SIG_TX_REQUEST) == 1) {
        signal_clear(SIG_TX_REQUEST);
        /* Handle the request. */
    }
}
```

Signals can also carry state values, for example `signal_emit(SIG_MODE, 2)`
or `signal_emit(SIG_PLAYER_READY, 1)`. Because the value remains set until
changed or cleared, a one-shot notification must be cleared by its receiver
(or producer), while a level flag can stay set for as long as the state is
active.

Only Apps in the active session run, and the bus is shared by that session's
Apps. On every session transition the kernel resets all signals to their
`bmx_signals_init(...)` values, so signals do not carry state across session
boundaries. Use static variables in a shared App if state must persist across
sessions.

## Signals in triggers

Triggers bind a signal value to a scheduler moment. Use the declarations from
`<kernel.h>`:

```c
bmx_trigger(SIG_TX_DONE, 1, tick, on_tx_done)
{
    signal_clear(SIG_TX_DONE);
    /* React to completion during the tick phase. */
}

bmx_trigger_scanline(SIG_HUD_ACTIVE, 1, 180, on_line_180_hud)
{
    /* Runs at scanline 180 only while SIG_HUD_ACTIVE matches. */
}
```

The available trigger moments are:

| Moment | When the trigger is checked |
| --- | --- |
| `enter` | When the session mounts the App. |
| `exit` | When the session unmounts the App. |
| `tick` | Once per frame in the tick phase. |
| `prevblank` | Once per frame before VBlank. |
| `vblank` | Once per frame during VBlank. |
| scanline | At the configured scanline (`bmx_trigger_scanline`). |

Matching rules:

- A trigger fires only when the signal's current value is non-zero.
- It fires when the current value equals the configured expected value, or
  when the expected value is `ANY_VALUE` (`0xFFFF`, matching any non-zero
  value).
- A trigger expecting `0` never fires; use `signal_clear()` to clear an active
  signal and another signal (or value) to report completion.
- Triggers are level-triggered: while the signal matches, the handler runs
  again on the next occurrence of that moment. Clear or change the signal in
  the handler for one-shot behavior.

At each scheduler moment, Apps run in session registration order. Within an
App, matching triggers run before that App's lifecycle hook for the same
moment. A signal emitted by an earlier App in the session list can therefore
be seen by a later App in the same frame/moment; if the producer is listed
after the consumer, the consumer observes it on the next pass.

Triggers and conditional scanline callbacks must be listed in the App's
`bmx_register_triggers(...)` block. With the 816-tcc toolchain used by this
project, pass the descriptor inline as in the example (rather than
`bmx_trig(...)` as an array element initializer):

```c
/* In the same App file as the bmx_trigger declarations. */
bmx_register_triggers(
    {SIG_TX_DONE, 1, tick, 0, on_tx_done, {0, 0, 0, 0, 0, 0}},
    {SIG_HUD_ACTIVE, 1, BMX_MOMENT_SCANLINE, 180, on_line_180_hud,
     {0, 0, 0, 0, 0, 0}});
```

Unconditional scanline hooks use `bmx_scanline(LINE, FUNC)` and are listed in
`bmx_register_scanlines(...)`. The kernel collects an active session's scanline
hooks when the session is mounted, sorts them by line, and caps them at
`BMX_MAX_SCANLINES` (16 by default).

See [Apps](apps.md) for the complete App template, and
[Architecture](architecture.md#triggers-and-scanlines) for the scheduler
order.

## Example: console-headless-message

The builtin example uses a signal to trigger its boot message:

- `src/distro_signals.h` declares `bmx_signals_enum(CONSOLE_BOOT_SIGNAL);`.
- `src/main.c` initializes it with `bmx_signals_init(0);` and mounts the App
  and `console_drv` in `CONSOLE_SESSION`.
- `src/message_app.c` emits `signal_emit(CONSOLE_BOOT_SIGNAL, 1)` from its
  `bmx_enter` hook. Its trigger registered for that signal at `tick` clears the
  signal and emits the console message once.

This is the whole IPC path: the App raises a signal, the signal gate is
evaluated on a scheduler moment, and the trigger handler reacts. The same
pattern works between any two Apps in the manifest, including libraries.

## Signals versus deferred calls

Signals store state and are read by receivers (or triggers) when they run.
`call(function)` is a separate mechanism: it queues a one-shot deferred
function call that runs at the deferred-call phase of the scheduler, before
`tick`. See [Architecture](architecture.md#signals-and-deferred-calls) for
both APIs and their scheduling points.
