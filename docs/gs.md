# Getting Started

The central components of HeroSDK are the GCC/LLVM toolchains, and the Linux image for CVA6, we will start by compiling them.

## Prior notes

```bash
# Before starting make sure you set up your environment on every terminal you use!
source scripts/setenv.sh
# Set up your FPGA specific variables too
source scripts/[your_fpga].sh
```

```bash
# Before starting make sure you are on the correct branch (the CVA6-SDK is platform-specific at the moment)
# You can choose between carfield/main and occamy/main
git checkout [platform]/main
git submodule update --init --recursive
# If you have old builds from other branches in the CVA6-sdk, it may worth deep cleaning it
cd cva6-sdk
git clean -fdx
git submodule foreach "git clean -fdx"
```

## Building the toolchains

### Building the GCC toolchain (riscv64-linux-gcc)

> __Note:__ If you don't plan to use CVA6, but only a PCIe device (i.e with the sg2042 host), this step is optional as you already have a Linux distribution and native GCC RISC-V compiler.

You will first need to build the RISCV64 Linux GCC compiler. This GCC compiler is used to compile the kernel and
Linux modules. It will also provide a RISCV64 standard library to be used later by the LLVM toolchain when compiler
Linux userspace applications

```bash
make hero-tc-gcc
```

> __Note:__ this command will just enter the CVA6-sdk which contains the configuration files to build the toolchain with Buildroot. It is equivalent to do:
```bash
make -C cva6-sdk all
```
(See the CVA6-sdk readme and Makefile for more infos)

You should now have the GCC toolchain installed in `cva6-sdk/buildroot/output/host/`

```bash
$ ls cva6-sdk/buildroot/output/host/    
bin  etc  include  lib  lib64  libexec  riscv64-buildroot-linux-gnu  sbin  share  usr
```

### Building the LLVM toolchain (riscv64-linux-clang) (riscv64-elf-clang) (riscv32-elf-clang)

In order to build heterogeneous applications, you need to build the multiarch LLVM compiler. This toolchain is based on LLVM15 and contains support for
the following extensions:

- Snitch: xssr xdma xfrep xmempool
- Smallfloat: ...
- Pulp: xpulpv

(See `toolchain/llvm-project/llvm/lib/Support/RISCVISAInfo.cpp`)

We will also build a C newlib for all the supported architecture (this will take multiple GB on disk).

```bash
make hero-tc-llvm
```

You should now have the LLVM toolchain and multiple newlibs installed in `install`

```bash
$ ls install 
bin  include  lib  libexec  rv32imafd-ilp32d  rv32imafdvzfh-ilp32d  rv32ima-ilp32  rv64g-lp64d  share
```

## Building the Linux image

> __Note:__ If you don't plan to use CVA6, but only a PCIe device (i.e with the sg2042 host), this step is optional as you already have a Linux distribution and native GCC RISC-V compiler.

You will now build the Linux image with the CVA6-SDK.

```bash
make hero-cva6-sdk-all
```

This will create multiple files in `cva6-sdk/install64` including:

- fw_payload.bin: OpenSBI with U-boot as a payload
- uImage: A Linux image ready to be read by u-boot (from a flash/file server)
- vmlinux: An intermediate result of the uImage, this can be used to obtain debug symbols

## Buiding the host runtime libraries

From now, you will need to select a platform to continue with, the platform is decided by the following variables:

- HERO_HOST can be
  - cva6
  - sg2042
- HERO_DEVICE can be
  - occamy_snitch_cluster
  - carfield_snitch_cluster
  - carfield_spatz_cluster
  - carfield_safety_island

### Building the Linux kernel module

The kernel modules are located in `sw/hero-driver`. The modules are shared for a platform. For instance, Carfield has a unique module that maps every island. If any island is not actually on-chip (on-FPGA) it will detect it and won't map it.

To build a kernel module do:

```bash
# Always make sure that you have sourced the setenv.sh
source scripts/setenv.sh
echo $HERO_ROOT

# Go the the module's source and compile it, for instance, for Carfield:
make -C sw/hero-driver/carfield

# Now, if you are cross-compiling a Linux image you can copy your module into your Linux image rootfs
cp sw/hero-driver/carfield/*.ko $HERO_ROOT/cva6-sdk/rootfs/root/
# Then make sure to rebuild the Linux image
make -C $HERO_ROOT/cva6-sdk clean images
# Your new image is in cva6-sdk/install64/uImage
```

__Note:__ Everytime your change the rootfs, you must update the Linux image like above.

### (Re-)building the LLVM libraries for RISC-V

> __Note:__ You don't need to do this if the machine on which you are compiling is also RISC-V based (i.e sg2042).

Later on, we will build the OpenMP Hero runtime library for RISC-V. This step will have as dependency some LLVM libraries, thus we need to recompile these LLVM libraries for RISC-V.

```bash
make -C $HERO_ROOT/sw/libllvm all
```

### Building the runtimes for the host

Now that you have the kernel module, you will need to build the host libraries that allow offloading.
- libhero: It bridges between the hardware drivers and the OpenMP runtime. You can find its code in `sw/libhero`,
- libomp: The OpenMP runtime. It is built in `sw/libomp` but its sources are in `toolchain/llvm-project/openmp`
- libllvm: Auxiliaries libraries needed by the OpenMP runtime. You have built this in previous step in `sw/libllvm`. You can find its code in `toolchain/llvm-project/llvm`

All these libraries are compiled for the host (RV64) using the GCC compiler you previously built.

You can compile all at once:

```bash
# Compile first the libhero (change HERO_HOST and HERO_DEVICE accordingly to your platform)
make -C $HERO_ROOT/sw/libhero HERO_HOST=sg2042 HERO_DEVICE=carfield_snitch_cluster clean all 2>&1 | tee out.log
# Then, compile the libllvm
make -C $HERO_ROOT/sw/libomp HERO_HOST=sg2042 HERO_DEVICE=carfield_snitch_cluster clean all 2>&1 | tee out.log
```

Similarly, you can deploy the libraries to the `rootfs` if you are cross-compiling a Linux image:

```bash
mkdir -p $(CVA6_SDK)/rootfs/usr/lib
cp $(HERO_ROOT)/sw/libomp/lib/*.so $(CVA6_SDK)/rootfs/usr/lib
cp $(HERO_ROOT)/sw/libhero/lib/*.so $(CVA6_SDK)/rootfs/usr/lib
# Now you need to rebuild your Linux image
make -C $HERO_ROOT/cva6-sdk clean images
```

## Buiding the device runtime library

The device software does not reside in this repository but directly with the hardware.
To build the device library, this repo will the hardware repos based on `platforms/platforms.mk`.

Go to [Targets](platforms/index.md) for more informations.

Once you built the device runtime, you can come back here and build an example application.

## Building the application

Since now, you have built:

- The GCC compiler for CVA6
- The Linux image for CVA6
- The kernel module to map the system's address map
- The host libraries (libllvm, libomp, libhero)
- The device library

You can go and build an example application in `apps`.

```bash
cd apps/omp/basic/axpy
# Attention to add the "all"
make HERO_HOST=sg2042 HERO_DEVICE=carfield_snitch_cluster all
# Turn on debugging
export LIBHERO_LOG=10
export LIBOMPTARGET_DEBUG=10
./axpy_carfield_snitch_cluster.elf
```
## Executing the application

### On Milk-V

If you are running on your local machine, you can execute directly your heterogeneous application as below:

```bash
# Again, make sure that you have source setenv.sh
source scripts/setenv.sh
# Add libhero and libomp to your LD_LIBRARY_PATH
export LD_LIBRARY_PATH=$HERO_ROOT/sw/libhero/lib:$HERO_ROOT/sw/libomp/lib:${LD_LIBRARY_PATH}
# Compile your app (attention to add the "all")
cd apps/omp/basic/axpy
make HERO_HOST=sg2042 HERO_DEVICE=carfield_snitch_cluster all
# Turn on debugging
export LIBHERO_LOG=10
export LIBOMPTARGET_DEBUG=10
# Execute!
./axpy_carfield_snitch_cluster.elf
```
