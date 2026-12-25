BLUMIX_DEVKIT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
BLUMIX_HOME ?= $(abspath $(BLUMIX_DEVKIT_DIR)/..)
BUILD_DIR ?= bin
KERNEL ?= $(BLUMIX_HOME)/kernel/kernel.c
SRC ?= src
LIBS ?= $(BLUMIX_LIBS)

ifeq ($(strip $(PVSNESLIB_HOME)),)
ifneq ($(wildcard $(BLUMIX_HOME)/pvsneslib/devkitsnes/snes_rules),)
PVSNESLIB_HOME := $(BLUMIX_HOME)/pvsneslib
else
$(error PVSnesLib not found. Set PVSNESLIB_HOME or install it under $(BLUMIX_HOME)/pvsneslib)
endif
endif

ifeq ($(strip $(ROMNAME)),)
$(error ROMNAME must be set before including devkitblumix/snes_rules.mk)
endif

KERNEL_OBJ := $(BUILD_DIR)/kernel.obj
KERNEL_SOURCE_OBJ := $(KERNEL:.c=.obj)

CFLAGS += -I$(BLUMIX_HOME)/kernel/include

include $(BLUMIX_HOME)/libs/libs.mk

CFLAGS += $(foreach lib,$(LIBS),-I$(BLUMIX_HOME)/libs/$(lib)/include)

include $(PVSNESLIB_HOME)/devkitsnes/snes_rules

# Rebuild objects when the headers or included kernel/library sources change.
BLUMIX_HEADERS := $(wildcard $(BLUMIX_HOME)/kernel/include/*.h) \
	$(wildcard $(BLUMIX_HOME)/kernel/include/kernel/*.h) \
	$(foreach lib,$(LIBS),$(wildcard $(BLUMIX_HOME)/libs/$(lib)/include/*.h)) \
	$(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.h))

$(KERNEL_SOURCE_OBJ): $(KERNEL) \
	$(wildcard $(abspath $(dir $(KERNEL)))/internal/*.c) $(BLUMIX_HEADERS)
$(foreach lib,$(LIBS),$(if $($(lib)_SOURCE),\
	$(eval $(patsubst %.c,%.obj,$($(lib)_SOURCE)): $(BLUMIX_HEADERS))))
ifneq ($(strip $(CFILES)),)
$(CFILES:.c=.obj): $(BLUMIX_HEADERS)
endif

# PVSnesLib emits the same .rodata/.bss section names for every C file.
# Give each object its own .rodata section to avoid WLA collisions, and append
# every .bss section to PVSnesLib's .bss so crt0 clears the whole BSS range at
# startup.
BMX_ASM_TAG = $(subst .,_,$(subst -,_,$(subst :,_,$(subst /,_,$*))))

%.obj: %.asm
	@echo Doing obj files from asm ...
	@sed -e 's/\.rodata/.rodata_$(BMX_ASM_TAG)/g' \
		-e 's/^\(\.RAMSECTION "\)\.bss\(".*\)$$/\1.bss_$(BMX_ASM_TAG)\2 APPENDTO ".bss"/' $< > $*.blumix.asm
	@$(AS) -d -s -x -o $@ $*.blumix.asm; \
		rc=$$?; rm -f $*.blumix.asm; exit $$rc

OFILES += $(KERNEL_OBJ) $(LIB_OBJECTS)

$(ROMNAME).sfc: $(OFILES)
	@echo Creating linkfile ...
	@echo '[objects]' > linkfile
	@for i in $(OFILES); do \
		echo $$i >> linkfile; \
	done

	@for i in $(shell ls $(LIBDIRSOBJSW)); do \
		echo $(LIBDIRSOBJSW)/$$i >> linkfile; \
	done

	@echo Linking ... $(notdir $@)
	@rm -f $(ROMNAME).sym
# -c should be removed ASAP ! It allow duplicate labels and definitions
	$(LD) -d -s -A -c -L ${LIBDIRSOBJS} linkfile $@

# remove unattended characters (use temp file for macOS/BSD sed compatibility)
	@sed 's/://' $(ROMNAME).sym > $(ROMNAME).sym.tmp && mv $(ROMNAME).sym.tmp $(ROMNAME).sym

# keep with section label if needed
	@cp -f $(ROMNAME).sym $(ROMNAME).symfull

# remove duplicated labels for mesen debugger (use temp file for macOS/BSD sed compatibility)
	@sed '/ SECTIONSTART_/d;/ SECTIONEND_/d;/ RAM_USAGE_SLOT_/d;' $(ROMNAME).sym > $(ROMNAME).sym.tmp && mv $(ROMNAME).sym.tmp $(ROMNAME).sym

	@echo
	@echo Build finished successfully !
	@echo

$(KERNEL_OBJ): $(KERNEL_SOURCE_OBJ)
	@mkdir -p $(dir $@)
	cp $< $@

.PHONY: objects
objects: $(OFILES)

.PHONY: buildActual
buildActual: $(OFILES) $(ROMNAME).sfc

.PHONY: clean-blumix
clean-blumix:
	rm -rf $(BUILD_DIR)
	rm -f $(KERNEL_SOURCE_OBJ) $(foreach lib,$(LIBS),$($(lib)_SOURCE:.c=.obj))
