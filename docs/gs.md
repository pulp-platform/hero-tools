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
# Get the useful somefules to start - TODO: Forks in "apps" are not all open-source yet
git submodule update --init --recursive -- buildroot sw toolchain
```

## Building the toolchains

### Building the GCC toolchain (riscv64-linux-gcc)

You will first need to build the RISCV64 Linux GCC compiler. This GCC compiler is used to compile the kernel and
Linux modules. It will also provide a RISCV64 standard library to be used later by the LLVM toolchain when compiling
Linux userspace applications

```bash
# This will create configure Buildroot for "hero-carfield-cmo" platform
make hero-tc-gcc
```

You now have the GCC toolchain installed in `buildroot/output/[platform]/host`

```bash
$ ls buildroot/output/hero-carfield-cmo/host
bin bin_toolchain etc  include  lib  lib64  libexec  riscv64-buildroot-linux-gnu  sbin  share  usr
```

You can now re-source `setenv.sh` to add `bin_toolchain` to your PATH.

```bash
# Before starting make sure you set up your environment on every terminal you use!
source scripts/setenv.sh
```

> __Note:__ We do not add the whole `bin` folder so you can use your own Python version etc. outside of Buildroot.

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

You now have the LLVM toolchain and multiple newlibs installed in `install`

```bash
$ ls install 
bin  include  lib  libexec  rv32imafd-ilp32d  rv32imafdvzfh-ilp32d  rv32ima-ilp32  rv64g-lp64d  share
```

> __Note:__ You may delete libraries you don't need (for instance `rv32imafdvzfh-ilp32d` if your design does not support RVV).

## Building the Linux image

> __Note:__ If you don't plan to use CVA6, but only a PCIe device (i.e with the sg2042 host), this step is optional as you already have a Linux distribution and native GCC RISC-V compiler.

You will now build the Linux image with Buildroot. This will also compile the Libhero `sw/libhero`, the Hero Driver `sw/hero-driver`,
the OpenMP library `sw/libomp`, and the heterogeneous BLAS library `app/omp/libs/OpenBLAS`.

```bash
make hero-pulp-linux-all
```

This will create multiple files in `buildroot/output/[platform]/images` including:

- fw_payload.bin: OpenSBI with U-boot as a payload
- uImage: A Linux image ready to be read by u-boot (from a flash/file server)

> __Note:__ By default, the OpenMP, Libhero and OpenBLAS library will be compiled for the device "carfield_spatz_cluster", if you want to change this, you can modify `buildroot/package/libhero/Config.in` before initializing the buildroot repo, or you can do the following after:
> ```bash
> cd buildroot/output/hero-carfield-cmo
> make menuconfig
> # Goto "External options"
> # Goto "Build ... for HERO"
> # Set "HERO device" to "carfield_snitch_cluster" or other
> ```
> Once you exit, this will update `.config` and you can rebuild these libraries:
> ```bash
> # In buildroot/output/hero-carfield-cmo
> make libhero-rebuild openblas-rebuild
> ```
> You can ensure the proper device have been built like so:
> ```bash
> # In buildroot/output/hero-carfield-cmo
>ls -l target/usr/lib/*{hero,blas}*
>libhero.so -> libhero_carfield_snitch_cluster.so
>libopenblas_riscv64_generic-r0.3.27.dev.so -> libopenblas_riscv64_generic-r0.3.27.carfield_snitch_cluster.so
>```

## Building the application

Your linux Image will contain now all the required libraries, you can now build an example application.

```bash
cd apps/omp/basic/offload_benchmark
# Build the application for your HERO_DEVICE
HERO_HOST=cva6 HERO_DEVICE=carfield_snitch_cluster make compile_exe
# Move the application to the Linux image
cp *.elf ${HERO_ROOT}/buildroot/output/hero-carfield-cmo/target/root/
```

Let's build also an OpenBLAS application:

```bash
cd apps/omp/blas/gemm
# Build the application for your HERO_DEVICE
HERO_HOST=cva6 HERO_DEVICE=carfield_snitch_cluster make compile_exe
# Move the application to the Linux image
cp *.elf ${HERO_ROOT}/buildroot/output/hero-carfield-cmo/target/root/
```

Now rebuild the Linux image

```bash
cd buildroot/output/hero-carfield-cmo
make all
```

## On Milk-V

### Running an application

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
