SHELL := /bin/sh

ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
EXAMPLES_DIR := $(ROOT)/examples
EXAMPLES := $(sort $(notdir $(patsubst %/Makefile,%,$(wildcard $(EXAMPLES_DIR)/*/Makefile))))
RUN_TARGETS := $(addprefix run_,$(EXAMPLES))
HEADLESS_TARGETS := $(addprefix run-headless_,$(EXAMPLES))
PVSNESLIB_VERSION := 4.8.0
MESENCE_VERSION := 2.2.1
PVSNESLIB_DIR := $(ROOT)/pvsneslib
MESENCE_DIR := $(ROOT)/mesence
PVSNESLIB_HOME ?= $(PVSNESLIB_DIR)
MESEN ?= $(MESENCE_DIR)/Mesen
# Seconds passed to MesenCE --timeout in headless test mode.
MESENCE_TEST_TIMEOUT ?= 30
PVSNESLIB_DEBUG ?=
HIROM ?=
FASTROM ?=

ifneq ($(wildcard $(PVSNESLIB_DIR)/devkitsnes/snes_rules),)
PVSNESLIB_HOME := $(PVSNESLIB_DIR)
endif

BLUMIX_HOME := $(ROOT)
export BLUMIX_HOME PVSNESLIB_HOME PVSNESLIB_DEBUG HIROM FASTROM
export MESEN MESENCE_TEST_TIMEOUT

BLUMIX_SUBMAKE_VARS := \
	BLUMIX_HOME="$(BLUMIX_HOME)" \
	PVSNESLIB_HOME="$(PVSNESLIB_HOME)" \
	PVSNESLIB_DEBUG="$(PVSNESLIB_DEBUG)" \
	HIROM="$(if $(filter 1,$(HIROM)),1,)" \
	FASTROM="$(if $(filter 1,$(FASTROM)),1,)" \
	MESEN="$(MESEN)" \
	MESENCE_TEST_TIMEOUT="$(MESENCE_TEST_TIMEOUT)"

.DEFAULT_GOAL := all
.PHONY: all build clean clean-setup setup setup-pvsneslib setup-mesence $(RUN_TARGETS) $(HEADLESS_TARGETS) format format-check

setup: setup-pvsneslib setup-mesence

setup-pvsneslib:
	@if [ "$$(uname -s)" != Linux ]; then echo "setup-pvsneslib supports Linux only" >&2; exit 1; fi
	@if [ -f "$(PVSNESLIB_DIR)/devkitsnes/snes_rules" ]; then echo "PVSnesLib $(PVSNESLIB_VERSION) already installed in $(PVSNESLIB_DIR)"; exit 0; fi
	@set -eu; archive="$$(mktemp)"; trap 'rm -f "$$archive"' EXIT; \
	  curl --disable -fL --retry 10 --retry-all-errors --retry-delay 5 \
	    "https://github.com/alekmaul/pvsneslib/releases/download/$(PVSNESLIB_VERSION)/pvsneslib_480_64b_linux_release.zip" -o "$$archive"; \
	  unzip -oq "$$archive" -d "$(ROOT)"; \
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

all: build

build:
	@set -eu; \
	for example in $(EXAMPLES); do \
		echo "Building example $$example ..."; \
		$(MAKE) -C "$(EXAMPLES_DIR)/$$example" $(BLUMIX_SUBMAKE_VARS) all; \
	done

clean:
	@set -eu; \
	for example in $(EXAMPLES); do \
		$(MAKE) -C "$(EXAMPLES_DIR)/$$example" $(BLUMIX_SUBMAKE_VARS) clean; \
	done

clean-setup:
	rm -rf "$(PVSNESLIB_DIR)" "$(MESENCE_DIR)"

$(RUN_TARGETS): run_%:
	@set -eu; \
	example="$(EXAMPLES_DIR)/$*"; \
	$(MAKE) -C "$$example" $(BLUMIX_SUBMAKE_VARS) all
	@set -eu; \
	if [ ! -x "$(MESEN)" ]; then \
		echo "MesenCE not found. Run 'make setup-mesence' or set MESEN" >&2; \
		exit 1; \
	fi; \
	rom="$$(find "$(EXAMPLES_DIR)/$*" -maxdepth 1 -type f -name '*.sfc' -print -quit)"; \
	if [ -z "$$rom" ]; then \
		echo "No .sfc ROM found for example '$*'" >&2; \
		exit 1; \
	fi; \
	echo "Running example $* in MesenCE ..."; \
	cd "$(ROOT)"; \
	"$(MESEN)" "$$rom"

$(HEADLESS_TARGETS): run-headless_%:
	@set -eu; \
	example="$(EXAMPLES_DIR)/$*"; \
	$(MAKE) -C "$$example" $(BLUMIX_SUBMAKE_VARS) all
	@set -eu; \
	if [ ! -x "$(MESEN)" ]; then \
		echo "MesenCE not found. Run 'make setup-mesence' or set MESEN" >&2; \
		exit 1; \
	fi; \
	if [ ! -f "$(ROOT)/scripts/headless.lua" ]; then \
		echo "Headless script not found: $(ROOT)/scripts/headless.lua" >&2; \
		exit 1; \
	fi; \
	rom="$$(find "$(EXAMPLES_DIR)/$*" -maxdepth 1 -type f -name '*.sfc' -print -quit)"; \
	if [ -z "$$rom" ]; then \
		echo "No .sfc ROM found for example '$*'" >&2; \
		exit 1; \
	fi; \
	echo "Running example $* headless in MesenCE ..."; \
	cd "$(ROOT)"; \
	"$(MESEN)" --testRunner --enableStdout --timeout=$(MESENCE_TEST_TIMEOUT) scripts/headless.lua "$$rom"

format:
	cmake -S "$(ROOT)" -B "$(ROOT)/.cmake-format"
	cmake --build "$(ROOT)/.cmake-format" --target clang-format

format-check:
	cmake -S "$(ROOT)" -B "$(ROOT)/.cmake-format"
	cmake --build "$(ROOT)/.cmake-format" --target clang-format-check
