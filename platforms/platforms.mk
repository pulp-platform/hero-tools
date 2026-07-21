# Copyright 2024 ETH Zurich and University of Bologna.
# Licensed under the Apache License, Version 2.0, see LICENSE for details.
# SPDX-License-Identifier: Apache-2.0
#
# Cyril Koenig <cykoenig@iis.ee.ethz.ch>

###############
# Carfield HW #
###############

HERO_CARFIELD_SPATZ_ROOT ?= $(HERO_PLATFORMS_DIR)/carfield_spatz
HERO_CARFIELD_SNITCH_ROOT ?= $(HERO_PLATFORMS_DIR)/carfield_snitch
HERO_CARFIELD_SAFETY_ROOT ?= $(HERO_PLATFORMS_DIR)/carfield_safety

HERO_CARFIELD_SPATZ_GIT_REF ?= ck/hero-ci/spatz-fence
HERO_CARFIELD_SNITCH_GIT_REF ?= ck/hero-ci/snitch-fence

HERO_ARTIFACTS_ROOT_carfield_safety-bit := $(HERO_ARTIFACTS_ROOT)/carfield_safety_bit
HERO_ARTIFACTS_ROOT_carfield_spatz-bit  := $(HERO_ARTIFACTS_ROOT)/carfield_spatz_bit
HERO_ARTIFACTS_ROOT_carfield_snitch-bit := $(HERO_ARTIFACTS_ROOT)/carfield_snitch_bit

# Escape shell to avoid executing it at parse time (before cloning the repo)
HERO_ARTIFACTS_VARS_carfield_safety-bit = GEN_NO_HYPERBUS=1 CARFIELD_CONFIG=carfield_l2dual_safe_periph   GEN_EXT_JTAG=1 XILINX_FLAVOR=bd VIVADO_MODE=batch XILINX_BOARD=vcu128 HERO_CARFIELD_HASH=$$(git -C $(HERO_CARFIELD_SAFETY_ROOT) rev-parse HEAD)
HERO_ARTIFACTS_VARS_carfield_spatz-bit  = GEN_NO_HYPERBUS=1 CARFIELD_CONFIG=carfield_l2dual_spatz_periph  GEN_EXT_JTAG=1 XILINX_FLAVOR=bd VIVADO_MODE=batch XILINX_BOARD=vcu128 HERO_CARFIELD_HASH=$$(git -C $(HERO_CARFIELD_SPATZ_ROOT) rev-parse HEAD)
HERO_ARTIFACTS_VARS_carfield_snitch-bit = GEN_NO_HYPERBUS=1 CARFIELD_CONFIG=carfield_l2dual_spatz_periph  GEN_EXT_JTAG=1 XILINX_FLAVOR=bd VIVADO_MODE=batch XILINX_BOARD=vcu128 HERO_CARFIELD_HASH=$$(git -C $(HERO_CARFIELD_SNITCH_ROOT) rev-parse HEAD)

# Only execute find after the clone was done (= is necessary and not :=)
HERO_ARTIFACTS_FILES_carfield_safety-bit = # Just use the hash, no file
HERO_ARTIFACTS_FILES_carfield_spatz-bit  =
HERO_ARTIFACTS_FILES_carfield_snitch-bit =

HERO_ARTIFACTS_DATA_carfield_safety-bit := $(HERO_CARFIELD_SAFETY_ROOT)/target/xilinx/out
HERO_ARTIFACTS_DATA_carfield_spatz-bit  := $(HERO_CARFIELD_SPATZ_ROOT)/target/xilinx/out
HERO_ARTIFACTS_DATA_carfield_snitch-bit := $(HERO_CARFIELD_SNITCH_ROOT)/target/xilinx/out

HERO_CARFIELD_SAFETY_BIT := $(HERO_CARFIELD_SAFETY_ROOT)/target/xilinx/out/carfield_bd_vcu128_carfield_l2dual_safe_periph.bit
HERO_CARFIELD_SPATZ_BIT := $(HERO_CARFIELD_SPATZ_ROOT)/target/xilinx/out/carfield_bd_vcu128_carfield_l2dual_spatz_periph.bit
HERO_CARFIELD_SNITCH_BIT := $(HERO_CARFIELD_SNITCH_ROOT)/target/xilinx/out/carfield_bd_vcu128_carfield_l2dual_spatz_periph.bit

# Clone carfield
$(HERO_CARFIELD_SPATZ_ROOT)/Bender.yml:
	[ ! -d $(dir $@) ] && git clone git@github.com:pulp-platform/carfield.git --branch=$(HERO_CARFIELD_SPATZ_GIT_REF) $(dir $@)

$(HERO_CARFIELD_SNITCH_ROOT)/Bender.yml:
	[ ! -d $(dir $@) ] && git clone git@github.com:pulp-platform/carfield.git --branch=$(HERO_CARFIELD_SNITCH_GIT_REF) $(dir $@)

# Build bistream and boot fpga per island
define hero_platforms_carfield =
$(HERO_CARFIELD_$(1)_BIT): | $(HERO_CARFIELD_$(1)_ROOT)/Bender.yml
	echo $(HERO_ARTIFACTS_VARS_carfield_$(2)-bit)
	cd $(HERO_CARFIELD_$(1)_ROOT) && source env/env-iis.sh && make venv && source .venv/bin/activate &&  make car-checkout car-hw-init
	cd $(HERO_CARFIELD_$(1)_ROOT) && source env/env-iis.sh && source .venv/bin/activate && make car-xil-all $(HERO_ARTIFACTS_VARS_carfield_$(2)-bit)

hero-carfield-$(2)-bit-all: $(HERO_CARFIELD_$(1)_BIT)

# TODO: Try this
hero-load-artifacts-carfield_$(2)-bit: $(HERO_CARFIELD_$(1)_ROOT)/Bender.yml
hero-carfield-$(2)-bit-all-artifacts: hero-load-artifacts-carfield_$(2)-bit $(HERO_CARFIELD_$(1)_BIT) hero-save-artifacts-carfield_$(2)-bit

hero-carfield-$(2)-bit-clean:
	make -C $(HERO_CARFIELD_ROOT) car-xil-clean
endef

$(eval $(call hero_platforms_carfield,SNITCH,snitch))
$(eval $(call hero_platforms_carfield,SPATZ,spatz))
$(eval $(call hero_platforms_carfield,SAFETY,safety))

.PHONY: hero-occamy-bit-all hero-occamy-bit-all-artifacts hero-occamy-bit-clean hero-occamy-sw-all hero-occamy-sw-clean
.PHONY: hero-carfield-safety-bit-all hero-carfield-safety-bit-all-artifacts hero-carfield-safety-bit-clean hero-carfield-safety-sw-all hero-carfield-safety-sw-clean hero-carfield-safety-boot
