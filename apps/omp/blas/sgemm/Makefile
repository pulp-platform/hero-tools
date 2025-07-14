# Copyright 2024 ETH Zurich and University of Bologna.
# Licensed under the Apache License, Version 2.0, see LICENSE for details.
# SPDX-License-Identifier: Apache-2.0
#
# Cyril Koenig <cykoenig@iis.ee.ethz.ch>
# Jonas Martin   <martinjo@student.ethz.ch>

DEVICES ?= snitch_cluster

SRCDIR          = $(realpath $(HERO_ROOT)/apps/omp)

CSRCS_HOST      = blas/sgemm/main.c
CSRCS           =

CFLAGS   += -O3 -g
CFLAGS   += -I$(HERO_ROOT)/apps/omp/libs/OpenBLAS/install/include
LDFLAGS  += -L$(HERO_ROOT)/apps/omp/libs/OpenBLAS/install/lib -Wl,-rpath,$(HERO_ROOT)/apps/omp/libs/OpenBLAS/install/lib -lopenblas_riscv64_generic-r0.3.27.dev -g
CFLAGS   += -v -debug -save-temps=obj

-include ../../common/default.mk

all: compile_exe
