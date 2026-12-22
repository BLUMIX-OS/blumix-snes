SHELL := /bin/sh

PVSNESLIB_VERSION := 4.8.0
MESENCE_VERSION := 2.2.1
PVSNESLIB_DIR := $(CURDIR)/pvsneslib
MESENCE_DIR := $(CURDIR)/mesence
MESENCE_TEST_TIMEOUT ?= 2147483


ifneq ($(wildcard $(PVSNESLIB_DIR)/devkitsnes/snes_rules),)
PVSNESLIB_HOME := $(PVSNESLIB_DIR)
else ifneq ($(strip $(PVSNESLIB_HOME)),)
export PVSNESLIB_HOME
endif

.PHONY: all buildActual clean clean-setup cleanLogs cleanRom cleanBuildRes setup setup-pvsneslib setup-mesence run format format-check

setup: setup-pvsneslib setup-mesence

setup-pvsneslib:
	@if [ "$$(uname -s)" != Linux ]; then echo "setup-pvsneslib supports Linux only" >&2; exit 1; fi
	@if [ -f "$(PVSNESLIB_DIR)/devkitsnes/snes_rules" ]; then echo "PVSnesLib $(PVSNESLIB_VERSION) already installed in $(PVSNESLIB_DIR)"; exit 0; fi
	@set -eu; archive="$$(mktemp)"; trap 'rm -f "$$archive"' EXIT; \
	  curl --disable -fL --retry 10 --retry-all-errors --retry-delay 5 \
	    "https://github.com/alekmaul/pvsneslib/releases/download/$(PVSNESLIB_VERSION)/pvsneslib_480_64b_linux_release.zip" -o "$$archive"; \
	  unzip -oq "$$archive" -d "$(CURDIR)"; \
	  test -f "$(PVSNESLIB_DIR)/devkitsnes/snes_rules"

setup-mesence:
	@if [ "$$(uname -s)" != Linux ]; then echo "setup-mesence supports Linux only" >&2; exit 1; fi
	@if [ -x "$(MESENCE_DIR)/Mesen" ]; then echo "MesenCE $(MESENCE_VERSION) already installed in $(MESENCE_DIR)"; exit 0; fi
	@set -eu; case "$$(uname -m)" in \
	  x86_64|amd64) asset="Mesen_$(MESENCE_VERSION)_Linux_x64.zip" ;; \
	  aarch64|arm64) asset="Mesen_$(MESENCE_VERSION)_Linux_ARM64.zip" ;; \
	  *) echo "Unsupported Linux architecture: $$(uname -m)" >&2; exit 1 ;; \
	  esac; \
	  archive="$$(mktemp)"; trap 'rm -f "$$archive"' EXIT; \
	  mkdir -p "$(MESENCE_DIR)"; \
	  curl --disable -fL --retry 10 --retry-all-errors --retry-delay 5 \
	    "https://github.com/nesdev-org/MesenCE/releases/download/$(MESENCE_VERSION)/$$asset" -o "$$archive"; \
	  unzip -oq "$$archive" -d "$(MESENCE_DIR)"; \
	  test -f "$(MESENCE_DIR)/Mesen"; chmod +x "$(MESENCE_DIR)/Mesen"


SETUP_ONLY_GOALS := setup setup-pvsneslib setup-mesence clean-setup format format-check
NEEDS_BUILD := $(if $(filter-out $(SETUP_ONLY_GOALS),$(if $(MAKECMDGOALS),$(MAKECMDGOALS),all)),yes,)
ifneq ($(NEEDS_BUILD),)
ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error PVSnesLib not found. Run 'make setup-pvsneslib' or set PVSNESLIB_HOME)
endif
export PVSNESLIB_HOME

CFLAGS += -Ilibterminal

export ROMNAME := blumix
export ROMTITLE := BLUMIX TERMINAL
export CARTRIDGETYPE := 01
export ROMSIZE := 08
export ROMBANKS := 08
export SRAMSIZE := 00
export COUNTRY := 10
export LICENSEECODE := 00
export VERSION := 00
include $(PVSNESLIB_HOME)/devkitsnes/snes_rules

all: buildActual
buildActual: $(OBJS) $(ROMNAME).sfc

run-headless: all
	@if [ ! -x "$(MESENCE_DIR)/Mesen" ]; then echo "MesenCE not found. Run 'make setup-mesence'" >&2; exit 1; fi
	@echo "Running headless. Press Ctrl+C to stop."
	@"$(MESENCE_DIR)/Mesen" --testRunner --enableStdout --timeout=$(MESENCE_TEST_TIMEOUT) scripts/run/run.lua "$(ROMNAME).sfc"

run: all
	@if [ ! -x "$(MESENCE_DIR)/Mesen" ]; then echo "MesenCE not found. Run 'make setup-mesence'" >&2; exit 1; fi
	@echo "Running window-mode. Press Ctrl+C to stop."
	@"$(MESENCE_DIR)/Mesen" "$(ROMNAME).sfc"

endif

clean: cleanBuildRes cleanRom cleanLogs

clean-setup:
	rm -rf "$(PVSNESLIB_DIR)" "$(MESENCE_DIR)"

format:
	cmake -S . -B .cmake-format
	cmake --build .cmake-format --target clang-format

format-check:
	cmake -S . -B .cmake-format
	cmake --build .cmake-format --target clang-format-check
