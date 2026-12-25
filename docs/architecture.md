# Architecture

## Kernel model

Blumix is a cooperative, session-based microkernel framework for PVSnesLib. The
precompiled `kernel.obj` owns `main()` and the frame loop. Distro code does not
define `main()`; it exports a ROM-resident `BmxSystemManifest` that the kernel
reads at startup.

The kernel discovers the manifest's sessions, signal bus, scanline queue, and
optional start and close hooks. Drivers, UI modules, and libraries under
`libs/` are Apps mounted by sessions. Because the SNES has no MMU, Blumix does
not provide hardware-enforced memory protection or process isolation; Apps are
cooperative and share the same address space.

The kernel is built as `bin/kernel.obj`. Selected libraries with an
implementation are built as `bin/libs/<name>.obj`. Both the kernel's `include/`
and each selected library's `include/` are added to the C include path.

## Frame scheduler

At startup the kernel clears the signal bus and deferred-call queue, invokes
the manifest's optional start hook, and applies the entry session. The frame
loop then runs in this order:

1. Wait for VBlank.
2. VBlank phase: run active session VBlank hooks and VBlank triggers.
3. Reset the per-frame scanline queue/order for scanline callbacks.
4. Apply a pending session transition if one was requested.
5. Run deferred calls queued with `call(function)`.
6. Tick phase: run active session tick hooks and triggers.
7. Pre-VBlank phase: run active session pre-VBlank hooks and triggers.
8. Repeat until shutdown is requested.

`enter` and `exit` App hooks run during session transitions (including mounting
the entry session at startup and unmounting the active session during
shutdown). `kernel_shutdown()` clears the running flag, causing the loop to
leave the frame loop, unmount the active session, and invoke the manifest's
optional close hook.

## Sessions

A distro composes Apps into sessions and marks one as the entry session. Each
session has its own set of mounted Apps; only the active session's hooks,
triggers, and scanlines run. Use:

- `session_switch(id)` to request a session change.
- `session_current()` to inspect the active session.

Applying a session transition runs the outgoing session's exit hooks, sets up
the incoming session's Apps and runs their enter hooks, and resets the shared
signal bus values to the initial values configured by the distro. A
transition requested during a phase takes effect at the session-transition
point of the scheduler. See [Sessions](sessions.md) for the manifest syntax,
registering multiple Apps and sessions, and transition rules.

## Signals and deferred calls

Apps communicate through the active session's WRAM signal bus. The distro
declares signal IDs and initial values in its manifest (shared IDs typically
come from a common `distro_signals.h` header). See [Signals](signals.md) for
the IPC patterns, trigger matching rules, and examples. Use:

- `signal_emit(signal_id, value)` to write a signal value.
- `signal_get(signal_id)` to read the current value.
- `signal_clear(signal_id)` to write zero, the inactive/cleared value.

A trigger matches a signal at a particular moment (`enter`, `exit`, `tick`,
`prevblank`, `vblank`, or a scanline). Value `0` means inactive/cleared;
`ANY_VALUE` (`0xFFFF`) matches any non-zero value.

`call(function)` queues a one-shot deferred call that runs at the next
deferred-call phase of the scheduler (before tick processing). The queue is
bounded; calls queued while it is full are dropped.

## Triggers and scanlines

Apps may declare reactive triggers tied to a signal and scheduler moment, and
scanline hooks tied to a scanline number. Conditional scanline triggers run at
a scanline only when their signal matches.

Every trigger and scanline hook must be listed in the App's
`bmx_register_triggers(...)` and `bmx_register_scanlines(...)` blocks. Scanline
hooks are sorted automatically per session; the default scanline capacity is
`BMX_MAX_SCANLINES` (16 unless overridden at build time).

See [Apps](apps.md) for the App structure and declaration macros.

## Runtime API

Public runtime interfaces are provided through `<kernel.h>`:

| API | Purpose |
| --- | --- |
| `session_switch(id)` | Request a session change. |
| `session_current()` | Return the active session id. |
| `signal_emit(id, value)` | Set a signal bus value. |
| `signal_get(id)` | Read a signal bus value. |
| `signal_clear(id)` | Clear a signal to zero. |
| `call(function)` | Queue a one-shot deferred call for the next tick phase. |
| `kernel_shutdown()` | Request kernel shutdown. |

The manifest and driver descriptors use the types in `<kernel/types.h>`. App and
manifest translation units include `<kernel.h>` and end with `<kernel_end.h>`.

## Assets

`<kernel/assets.h>` embeds binary assets in superfree ROM sections:

- `bmx_asset(name, "path")` embeds a file as the symbol `name` (and end symbol
  `name_end`).
- `bmx_asset_size(name)` returns the asset's exact size as a `u16`.
- `bmx_asset64`, `bmx_asset96`, `bmx_asset128`, `bmx_asset160`,
  `bmx_asset192`, `bmx_asset224`, and `bmx_asset256` split larger assets into
  32 KB chunks placed in superfree sections.
- `bmx_asset32(name, "path")` is an alias of `bmx_asset`.

Assets are linked with the program and available for direct access by symbol.
