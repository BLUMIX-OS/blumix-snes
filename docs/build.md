# Build

## Prerequisites and setup

Clone the repository with submodules and install GNU Make, CMake, and
`clang-format`:

```sh
git clone --recurse-submodules https://github.com/BLUMIX-OS/blumix-snes.git
cd blumix-snes
```

On Linux, setup downloads the pinned toolchain into the repository:

- `make setup` runs both setup targets.
- `make setup-pvsneslib` downloads PVSnesLib 4.8.0 into `pvsneslib/`.
- `make setup-mesence` downloads MesenCE 2.2.1 into `mesence/` for Linux
  x86_64 and aarch64.
- `make clean-setup` removes the downloaded `pvsneslib/` and `mesence/`
  directories.

On other platforms, install PVSnesLib manually and set `PVSNESLIB_HOME` to its
root. The Makefiles use GNU Make and a POSIX-compatible shell. On Windows, use
an MSYS2/MinGW environment with Unix-style paths for PVSnesLib, as expected by
PVSnesLib's own rules.

To configure clangd, refer to `.clangd.example` and update paths to match the
local PVSnesLib installation.

## Root targets

The root `Makefile` discovers builtin examples from `examples/*/Makefile`:

- `make` builds every discovered example. Each example produces its linked ROM
  plus `bin/kernel.obj` and `bin/libs/<name>.obj` for selected libraries.
- `make clean` cleans every discovered example.
- `make run_<example>` builds and runs an example interactively in MesenCE
  from the repository root.
- `make run-headless_<example>` builds and runs an example headlessly through
  `scripts/headless.lua`. See [Testing](testing.md).

Root run targets forward `BLUMIX_HOME`, `PVSNESLIB_HOME`, `PVSNESLIB_DEBUG`,
`HIROM`, `FASTROM`, `MESEN`, and `MESENCE_TEST_TIMEOUT` to the example build.

## Distro and portable example Makefiles

Start from `examples/console-headless-message/` or create a separate project
directory. Builtin example Makefiles deliberately have no repository-relative
defaults for `BLUMIX_HOME` or `PVSNESLIB_HOME`, so they can be copied
standalone. A distro Makefile sets ROM metadata and options, `SRC`, and `LIBS`,
then includes the Blumix rules:

```make
BLUMIX_HOME ?= /path/to/blumix-snes
SRC ?= src
LIBS ?= console_drv
ROMNAME := my-distro
ROMTITLE := MY DISTRO
CARTRIDGETYPE := 01
ROMSIZE := 08
ROMBANKS := 08
SRAMSIZE := 00
COUNTRY := 10
LICENSEECODE := 00
VERSION := 00
include $(BLUMIX_HOME)/devkitblumix/snes_rules.mk

.PHONY: all clean
all: buildActual

clean: cleanBuildRes cleanRom clean-blumix
	rm -f $(ROMNAME).log $(ROMNAME).symfull
```

`BLUMIX_HOME` must be set to a Blumix checkout, either in the environment,
via `make BLUMIX_HOME=...`, or in the Makefile. A standalone copy therefore
requires an explicit `BLUMIX_HOME` and can either use `PVSNESLIB_HOME` or find
PVSnesLib under `BLUMIX_HOME/pvsneslib`. The example Makefile errors if
`BLUMIX_HOME` is empty.

`SRC` defaults to `src` and follows PVSnesLib's source discovery conventions: a
source directory or list of directories, with C and assembly sources
discovered in the root and up to three levels beneath each directory. Distro
source exports a `BmxSystemManifest` via `<kernel_end.h>` and must not define
`main()`.

`devkitblumix/snes_rules.mk` copies the kernel to `bin/kernel.obj`, copies each
selected implemented library to `bin/libs/<name>.obj`, adds the kernel and
selected library include directories to the compiler include path, includes
PVSnesLib's `snes_rules`, and links the ROM. The kernel is built from the single
`kernel/kernel.c` entry point into one `kernel.obj`, and each library is built
into one `<name>.obj`; distro source files can produce as many objects as
needed. The rules also rebuild the kernel object, library objects, and distro
objects when their headers or included kernel sources change.

### Custom WLA object rule

The Blumix rules override PVSnesLib's `%.obj: %.asm` rule. PVSnesLib emits the
same `.rodata` and `.bss` section names for every C file, which makes WLA
collide when several objects are linked. Before assembling each object, the
rule rewrites the generated `.asm` file with `sed`:

- `.rodata` becomes `.rodata_<tag>` so each object has its own read-only data
  section.
- `.RAMSECTION ".bss" ...` becomes `.bss_<tag> ... APPENDTO ".bss"` so every
  object's BSS is appended to one `.bss` section. WLA sizes that merged section
  and PVSnesLib's crt0 clears the whole BSS range at startup.

`<tag>` is the object path with `/`, `:`, `-`, and `.` replaced by `_`. The
same link rule writes `[objects]` entries for the kernel, library objects,
distro objects, and PVSnesLib objects; libraries are normal link objects and do
not use a separate `[libraries]` section.

## Libraries

Select optional libraries with a space-separated `LIBS` list, for example
`LIBS := console_drv`. Each selected library is provided by:

```
libs/<name>/<name>.mk
libs/<name>/<name>.c          (when it has a compiled implementation)
libs/<name>/include/<name>.h
```

A selected name without its corresponding `<name>.mk` is an error. Implemented
libraries are compiled/copied to `bin/libs/<name>.obj`, and their include
directory is added to the compiler search path. A header-only library can
leave `<name>_SOURCE :=` empty in its `<name>.mk`; `libs/terminal` uses this
form because it currently has no compiled implementation. A distro
can build without optional libraries with `LIBS :=`. Library sources follow
the convention that `<name>.c` is the single entry point; additional
implementation files can be included from it or the library can define its
own rules in `<name>.mk`.

Library objects are linked as normal objects: `snes_rules.mk` adds them to
`OFILES`, and they appear under `[objects]` in the WLA linkfile alongside the
kernel, distro, crt0, and PVSnesLib objects.

Libraries are Apps and use the same App structure as other modules. See
[Apps](apps.md) and the [library index](libs/README.md).

## Formatting and release packaging

`make format` formats and `make format-check` verifies all C source and header
files under `kernel/`, `libs/`, and `examples/*/src/`, excluding the vendored
`libs/terminal/include/` headers. Both targets use CMake and `clang-format`.
CI runs `make format-check`. The release workflow builds the examples and
packages `kernel.obj` and `libs` from the example `bin/` directory into
`libs.tar.gz`.
