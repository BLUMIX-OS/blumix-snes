# Testing and Running

## Interactive runs

From the repository root, a per-example target builds the example and launches
MesenCE interactively:

```sh
make run_console-headless-message
```

The root target builds in `examples/<example>/` and launches MesenCE from the
repository root with the example's `.sfc` ROM. If MesenCE is not at
`mesence/Mesen`, set `MESEN` to the executable path.

## Headless runs

`run-headless_<example>` builds the example and runs it through MesenCE's test
runner with `scripts/headless.lua`:

```sh
make run-headless_console-headless-message
```

The headless command has the form:

```sh
"$(MESEN)" --testRunner --enableStdout --timeout=$(MESENCE_TEST_TIMEOUT) scripts/headless.lua <rom>
```

`--enableStdout` allows the Lua harness to emit the captured console output on
standard output. `MESENCE_TEST_TIMEOUT` is passed to MesenCE's `--timeout`
option and can be overridden in the environment or on the `make` command line;
its default is defined by the root `Makefile`. All root run targets forward
`BLUMIX_HOME`, `PVSNESLIB_HOME`, `PVSNESLIB_DEBUG`, `HIROM`, `FASTROM`,
`MESEN`, and `MESENCE_TEST_TIMEOUT` to the example build.

## Headless Lua harness

`scripts/headless.lua` is a MesenCE `--testRunner` Lua script. It works around
the fact that MesenCE 2.2.1 does not implement SNES debug register `$21FC`
natively:

- It registers a write callback on `$21FC` with `emu.addMemoryCallback(...)`.
- Writes to `$21FC` come from PVSnesLib's `consoleNocashMessage()` (wrapped by
  [`console_drv`](libs/console_drv.md)).
- The script decodes the newline-terminated console output, prints the decoded
  message, and stops emulation with `emu.stop(0)` once a complete message line
  has been received.
- If no complete message line arrives, a bounded frame fallback stops emulation
  so a headless test cannot hang indefinitely.

To use a custom emulator binary, point `MESEN` at it, for example:

```sh
make run-headless_console-headless-message MESEN=/path/to/Mesen
```

The builtin `console-headless-message` example selects `LIBS := console_drv`
and emits a console debug message so the headless target prints it and exits.
