# Copyright 2024 ETH Zurich and University of Bologna.
# Licensed under the Apache License, Version 2.0, see LICENSE for details.
# SPDX-License-Identifier: Apache-2.0
#
# Cyril Koenig <cykoenig@iis.ee.ethz.ch>

# Path to the root of the repository
HERO_ROOT ?= $(realpath ../..)

# cva6 and sg2042 supported
HERO_HOST   ?=
# occamy_snitch_cluster carfield_safety_island carfield_spatz_cluster carfield_snitch_cluster
HERO_DEVICE ?=

# Toolchain
CROSS_COMPILE ?=
CC      := $(CROSS_COMPILE)gcc
AR      := $(CROSS_COMPILE)ar
OBJDUMP := $(CROSS_COMPILE)objdump
DEVICE_CC := $(HERO_INSTALL)/bin/clang

#
# Host library
#

# Host specific variables
CFLAGS_HOST_cva6   := -DHOST_MBOX_CYCLES=50
CFLAGS_HOST_sg2042 := -DHOST_COHERENT_IO -DHOST_MBOX_CYCLES="(1*2000000000/25000000)"

# Device specific variables
CFLAGS_HOST_carfield_safety_island := -I src/host/carfield -I $(HERO_ROOT)/sw/hero-driver/carfield
SRCS_HOST_carfield_safety_island   := src/host/carfield/safety_island.c

CFLAGS_HOST_carfield_spatz_cluster := -I src/host/carfield -I $(HERO_ROOT)/sw/hero-driver/carfield -DDEVICE_IOMMU
SRCS_HOST_carfield_spatz_cluster   := src/host/carfield/spatz_cluster.c

CFLAGS_HOST_carfield_snitch_cluster := -I src/host/carfield -I $(HERO_ROOT)/sw/hero-driver/carfield -DDEVICE_IOMMU
SRCS_HOST_carfield_snitch_cluster   := src/host/carfield/snitch_cluster.c

CFLAGS_HOST_occamy_snitch_cluster := -I src/host/occamy -I $(HERO_ROOT)/sw/hero-driver/occamy
SRCS_HOST_occamy_snitch_cluster   := src/host/occamy/snitch_cluster.c

# Final variables
CFLAGS_HOST := $(CFLAGS_HOST_$(HERO_HOST)) $(CFLAGS_HOST_$(HERO_DEVICE))
CFLAGS_HOST += -Wall -O3 -g -fPIC -march=rv64gc_zicbom_zifencei
CFLAGS_HOST += -Iinclude -Isrc -Ivendor/o1heap/o1heap

SRCS_HOST   := src/host/common/hero_api.c src/host/common/mailbox.c vendor/o1heap/o1heap/o1heap.c $(SRCS_HOST_$(HERO_DEVICE))
OBJS_HOST   := $(SRCS_HOST:%.c=%.o)

# Outputs
all: lib/libhero_$(HERO_DEVICE).so lib/libhero_$(HERO_DEVICE).a lib/libhero_$(HERO_DEVICE).dump libdev/libhero_$(HERO_DEVICE).a libdev/libhero_$(HERO_DEVICE).dump

src/host/%.o : src/host/%.c
	$(CC) $(CFLAGS_HOST) $^ -c -o $@

lib/libhero_$(HERO_DEVICE).so: $(OBJS_HOST) | check_platform
	mkdir -p lib
	$(CC) $(CFLAGS) -shared -o $@ $^

lib/libhero_$(HERO_DEVICE).a: $(OBJS_HOST) | check_platform
	mkdir -p lib
	$(AR) rvs -o $@ $^

#
# Device library
#

CFLAGS_DEVICE_carfield_spatz_cluster := -march=rv32imafdvzfh_xdma -mabi=ilp32d --sysroot=$(HERO_INSTALL)/rv32imafdvzfh-ilp32d/riscv32-unknown-elf -I src/device/carfield -D__HERO_CARFIELD_SPATZ_CLUSTER
SRCS_DEVICE_carfield_spatz_cluster   := src/device/carfield/spatz_crt0.S

CFLAGS_DEVICE_carfield_snitch_cluster := -march=rv32imafdvzfh_xdma -mabi=ilp32d --sysroot=$(HERO_INSTALL)/rv32imafdvzfh-ilp32d/riscv32-unknown-elf -I src/device/carfield -D__HERO_CARFIELD_SNITCH_CLUSTER
SRCS_DEVICE_carfield_snitch_cluster   := src/device/carfield/snitch_crt0.S


CFLAGS_DEVICE := $(CFLAGS_DEVICE_$(HERO_DEVICE))
CFLAGS_DEVICE += -Wall -O3 -fPIC -std=gnu11
CFLAGS_DEVICE += -Iinclude -Isrc -Isrc/device -Iinclude/libhero/device

SRCS_DEVICE := src/device/omptarget.c src/device/printf.c src/device/sw_mailbox.c $(SRCS_DEVICE_$(HERO_DEVICE))
OBJS_DEVICE := $(addsuffix .o,$(basename $(SRCS_DEVICE)))

src/device/%.o : src/device/%.c
	$(DEVICE_CC) $(CFLAGS_DEVICE) $^ -c -o $@

src/device/%.o : src/device/%.S
	$(DEVICE_CC) $(CFLAGS_DEVICE) $^ -c -o $@

libdev/libhero_$(HERO_DEVICE).a: $(OBJS_DEVICE) | check_platform
	mkdir -p libdev
	$(AR) rvs -o $@ $^

%.dump : %.a
	$(OBJDUMP) -S $^ > $@

check_platform:
	@if [[ -z "$(subst ",\",$(CFLAGS_HOST_$(HERO_HOST)))" ]]; then echo "Incorrect HERO_HOST selected"; exit 1; fi
	@if [[ -z "$(subst ",\",$(CFLAGS_HOST_$(HERO_DEVICE)))" ]]; then echo "Incorrect HERO_DEVICE selected"; exit 1; fi

clean:
	find . -name "*.o" -delete
	find . -name "*.d" -delete
	find . -name "*.so" -delete
	find . -name "*.a" -delete

.PHONY: clean check_platform
