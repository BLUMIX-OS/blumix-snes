BLUMIX_LIBS := $(notdir $(patsubst %/,%,$(dir $(wildcard $(BLUMIX_HOME)/libs/*/*.mk))))
LIBS ?= $(BLUMIX_LIBS)

$(foreach lib,$(LIBS),$(if $(wildcard $(BLUMIX_HOME)/libs/$(lib)/$(lib).mk),,$(error Unknown Blumix library '$(lib)' in $(BLUMIX_HOME)/libs)))

include $(foreach lib,$(LIBS),$(BLUMIX_HOME)/libs/$(lib)/$(lib).mk)

$(foreach lib,$(LIBS),$(eval $(lib)_SOURCE ?= $(BLUMIX_HOME)/libs/$(lib)/$(lib).c))
$(foreach lib,$(LIBS),$(if $($(lib)_SOURCE),$(if $(wildcard $($(lib)_SOURCE)),,$(error Source for library '$(lib)' not found: $($(lib)_SOURCE)))))

LIB_OBJECTS := $(foreach lib,$(LIBS),$(if $($(lib)_SOURCE),$(BUILD_DIR)/libs/$(lib).obj))

define BLUMIX_LIBRARY_RULES
$(BUILD_DIR)/libs/$(1).obj: $(patsubst %.c,%.obj,$($(1)_SOURCE))
	@mkdir -p $$(dir $$@)
	cp $$< $$@
endef

$(foreach lib,$(LIBS),$(if $($(lib)_SOURCE),$(eval $(call BLUMIX_LIBRARY_RULES,$(lib)))))
