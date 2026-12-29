# Blumix Documentation

Blumix is a cooperative, session-based SNES kernel/micro-framework for
PVSnesLib. The precompiled `kernel.obj` owns `main()` and the frame loop; a
distro supplies a ROM-resident `BmxSystemManifest` that composes Apps into
sessions. There is no MMU on the SNES, so Blumix provides no hardware-enforced
memory protection or process isolation.

## Documentation map

- [Architecture](architecture.md) — kernel responsibilities, frame scheduler,
  sessions, signal bus, deferred calls, triggers, scanline callbacks, runtime
  API, and embedded assets.
- [Sessions](sessions.md) — application entry point in the distro manifest,
  registering multiple Apps and sessions, session switching and lifecycle,
  and the example walkthrough.
- [Signals](signals.md) — internal IPC between Apps in a session, signal bus
  API, initial values, triggers, conditional scanlines, and examples.
- [Apps](apps.md) — App template, headers, lifecycle hooks, triggers and
  scanlines, shared signal headers, distro manifest composition, and libraries
  as Apps.
- [Build](build.md) — root build, distro Makefiles, portable standalone
  examples, library selection and linking, setup targets, formatting, release
  packaging, and platform notes.
- [Testing](testing.md) — interactive `run_<example>` and headless
  `run-headless_<example>` MesenCE targets, forwarded variables, and how
  `scripts/headless.lua` captures `$21FC` console output.
- [Libraries](libs/README.md) — index of optional library/App documentation.
  - [console_drv](libs/console_drv.md) — bounded console debug library/App
    using PVSnesLib's `consoleNocashMessage()`.

## Repository layout

```
devkitblumix/snes_rules.mk   Distro build template and PVSnesLib integration
kernel/                      Kernel sources and public headers
libs/<name>/                 Optional library/App source and headers
libs/libs.mk                 Library discovery and object build rules
examples/<example>/          Builtin example/distro projects
scripts/headless.lua         MesenCE --testRunner Lua harness for headless runs
```

`examples/console-headless-message/` is the portable builtin example. It uses
`console_drv` to emit a console debug message in headless mode and serves as a
structural reference; real distros supply their own system composition, Apps,
assets, and ROM configuration.
