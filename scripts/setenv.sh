# Copyright 2024 ETH Zurich and University of Bologna.
# Licensed under the Apache License, Version 2.0, see LICENSE for details.
# SPDX-License-Identifier: Apache-2.0
#
# Cyril Koenig <cykoenig@iis.ee.ethz.ch>

export HERO_ROOT=$(pwd)
#export CVA6_SDK=$HERO_ROOT/cva6-sdk
export HERO_BR_OUTPUT=$HERO_ROOT/buildroot/output/hero-carfield-cmo
export HERO_INSTALL=$HERO_ROOT/install
export RISCV=$HERO_BR_OUTPUT/host/
export RV64_SYSROOT=$RISCV/riscv64-buildroot-linux-gnu/sysroot

# If we are running on a RISC-V machine, we don't need to cross compile
if ! uname -a | grep -q 'riscv64' ; then
	export CROSS_COMPILE=$RISCV/bin/riscv64-buildroot-linux-gnu-
fi

# For Occamy bootrom
# export UBOOT_SPL_BIN=$CVA6_SDK/install64/u-boot-spl.bin
# export UBOOT_ITB=$CVA6_SDK/install64/u-boot.itb

# Add linux-gcc and clang to path
export PATH=$RISCV/bin_toolchain:$PATH
export PATH=$HERO_INSTALL/bin:$PATH

export HERO_ARTIFACTS_ROOT=/usr/scratch2/wuerzburg/cykoenig/memora/hero

export CARFIELD_ROOT=$HERO_ROOT/platforms/carfield
export OCCAMY_ROOT=$HERO_ROOT/platforms/occamy
