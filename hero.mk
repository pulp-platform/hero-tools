# Copyright 2024 ETH Zurich and University of Bologna.
# Licensed under the Apache License, Version 2.0, see LICENSE for details.
# SPDX-License-Identifier: Apache-2.0
#
# Cyril Koenig <cykoenig@iis.ee.ethz.ch>

HERO_PLATFORMS_DIR := $(HERO_ROOT)/platforms
HERO_SW_DIR := $(HERO_ROOT)/sw
HERO_ARTIFACTS_DIR := $(HERO_ROOT)/artifacts

all:
	echo "Hello world, help message incoming"

########################
# Artifacts management #
########################

include $(HERO_ARTIFACTS_DIR)/artifacts.mk

#############
# Platforms #
#############

include $(HERO_PLATFORMS_DIR)/platforms.mk

############
# Linux    #
############

HERO_BR_OUTPUT_DIR := $(HERO_ROOT)/buildroot/output/hero-carfield-cmo
HERO_LINUX_CROSS_COMPILE := $(HERO_BR_OUTPUT_DIR)/host/bin/riscv64-buildroot-linux-gnu-

HERO_ARTIFACTS_ROOT_tc-gcc :=
HERO_ARTIFACTS_DATA_tc-gcc :=
HERO_ARTIFACTS_VARS_tc-gcc :=
HERO_ARTIFACTS_FILES_tc-gcc :=

# Cross compiler *Linux* gcc toolchain
$(HERO_BR_OUTPUT_DIR):
	make -C $(HERO_ROOT)/buildroot $@

$(HERO_LINUX_CROSS_COMPILE)gcc: | $(HERO_BR_OUTPUT_DIR)
	make -C $(HERO_BR_OUTPUT_DIR) toolchain

# Compile linux image (needs LLVM to embed LibHero in it)
$(HERO_BR_OUTPUT_DIR)/images/uImage: | $(HERO_INSTALL)/bin/clang
	make -C $(HERO_BR_OUTPUT_DIR) all

hero-tc-gcc: $(HERO_LINUX_CROSS_COMPILE)gcc

hero-tc-gcc-sdk:
	make -C $(HERO_BR_OUTPUT_DIR) prepare-sdk

hero-tc-gcc-artifacts: hero-load-artifacts-tc-gcc $(HERO_LINUX_CROSS_COMPILE)gcc hero-save-artifacts-tc-gcc

hero-cva6-sdk-clean:
	make -C $(HERO_CVA6_SDK_DIR) clean

hero-pulp-linux-all: $(HERO_BR_OUTPUT_DIR)/images/uImage

########
# LLVM #
########

HERO_ARTIFACTS_ROOT_tc-llvm := $(HERO_ARTIFACTS_ROOT)/tc_llvm
HERO_ARTIFACTS_DATA_tc-llvm := $(HERO_INSTALL)
HERO_ARTIFACTS_VARS_tc-llvm := "$(shell git submodule status | grep llvm-project)"
HERO_ARTIFACTS_FILES_tc-llvm := $(HERO_ROOT)/toolchain/*.sh $(shell find $(HERO_ROOT)/toolchain/llvm-support -type f)

# Cross compiler LLVM host/device toolchain with newlib + rt32
$(HERO_INSTALL)/bin/clang:
	mkdir -p $(HERO_ROOT)/output/tc-llvm/
	cd $(HERO_ROOT)/output/tc-llvm/ && $(HERO_ROOT)/toolchain/setup-llvm.sh Release
.PRECIOUS: $(HERO_INSTALL)/bin/clang

# Build newlib for a MARCH ($1) and MABI $(2) couple
HERO_DEVS_NEWLIB :=
define hero_devs_build_newlib =
$(HERO_INSTALL)/$(1)-$(2): | $(HERO_INSTALL)/bin/clang
	mkdir -p $(HERO_ROOT)/output/tc-llvm/
	cd $(HERO_ROOT)/output/tc-llvm/ && MARCH=$(1) MABI=$(2) ARCHBITS=$(3) $(HERO_ROOT)/toolchain/setup-llvm-device.sh $(HERO_ROOT)/toolchain/llvm-project
HERO_DEVS_NEWLIB += $(HERO_INSTALL)/$(1)-$(2)
.PRECIOUS: $(HERO_INSTALL)/$(1)-$(2)
endef
# Todo check for c(ompressed) support
#$(eval $(call hero_devs_build_newlib,rv32ima,ilp32,32))
$(eval $(call hero_devs_build_newlib,rv32imafd,ilp32d,32))
$(eval $(call hero_devs_build_newlib,rv32imafdvzfh,ilp32d,32))
#$(eval $(call hero_devs_build_newlib,rv64g,lp64d,64))

hero-tc-llvm-%: $(HERO_INSTALL)/bin/clang $(filter $(HERO_INSTALL)/$*-%,$(HERO_DEVS_NEWLIB))
hero-tc-llvm: $(HERO_INSTALL)/bin/clang $(HERO_DEVS_NEWLIB)
hero-tc-llvm-artifacts: hero-load-artifacts-tc-llvm $(HERO_INSTALL)/bin/clang $(HERO_DEVS_NEWLIB) hero-save-artifacts-tc-llvm
    # $(HERO_DEVS_NEWLIB) should be more recent than clang for GNU Make
	touch $(HERO_DEVS_NEWLIB)

###############
# SW runtimes #
###############

include $(HERO_SW_DIR)/sw.mk

##########
# Footer #
##########

.PHONY: all hero-tc-gcc hero-cva6-sdk-all hero-tc-llvm

ifndef HERO_INSTALL
$(error HERO_INSTALL is not set, please source scripts/setenv.sh from the the root)
endif

ifndef HERO_ROOT
$(error HERO_ROOT is not set, please execute me from the root of the repository)
endif
