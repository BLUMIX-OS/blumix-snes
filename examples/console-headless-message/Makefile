ifeq ($(strip $(BLUMIX_HOME)),)
$(error BLUMIX_HOME must be set to a Blumix SNES checkout, e.g. BLUMIX_HOME=/path/to/blumix-snes)
endif

SRC ?= src
LIBS ?= console_drv

ROMNAME := console-headless-message
ROMTITLE := BLUMIX CONSOLE TEST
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
