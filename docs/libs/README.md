# Libraries

Optional libraries live under `libs/<name>/` and are selected per distro with
the `LIBS` Makefile variable. Each library with compiled code has a
`<name>.mk` fragment, `<name>.c` implementation entry point, and
`include/<name>.h` public header. Libraries are themselves Blumix Apps: they
use `#define APP NAME`, `bmx_app_extern(NAME)` in their header,
`<kernel_end.h>` in their source, and are mounted with `bmx_app_ref(NAME)`.

## Documented libraries

- [console_drv](console_drv.md) — implemented library/App that formats bounded
  console messages and forwards them to PVSnesLib's `consoleNocashMessage()`
  debug console (`$21FC`).

## Other library directories

- `libs/terminal/` — vendored public headers under `libs/terminal/include/`
  with no compiled implementation yet (`terminal_SOURCE :=` in `terminal.mk`).

See [Build](../build.md#libraries) for library selection and linkfile rules
and [Apps](../apps.md) for the App structure used by libraries.
