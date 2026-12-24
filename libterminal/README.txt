Libterminal
==========

A C header library for terminal instruction and message definitions.

Headers
-------

Using as a Git submodule
------------------------

Add this repository to another repository as a submodule. Replace the URL
below with this repository's Git URL:

  git submodule add <repository-url> third_party/libterminal
  git commit -m "Add libterminal submodule"

After cloning the parent repository, initialize its submodules with:

  git submodule update --init --recursive

The library headers use angle-bracket includes (`<...>`), not quoted includes
(`"..."`). Configure the compiler's include search path with `-I` pointing to
the directory containing `libterminal.h` (the submodule root). This is
required so both your source files and the library's own headers can resolve
the public header paths:

  gcc -Ithird_party/libterminal -c example.c

Always include the headers with angle brackets:

  #include <libterminal.h>

Use the umbrella header for the complete API, or include only the needed part:

  #include <libterminal/defs.h>
  #include <libterminal/msg.h>

Available headers
-----------------

libterminal.h
  Umbrella header. Includes `libterminal/defs.h` and `libterminal/msg.h`.

libterminal/defs.h
  Core integer types and terminal instruction constants.

libterminal/msg.h
  Message and raw-data sending declarations.

The headers are standalone C headers and do not require a separate build step.


