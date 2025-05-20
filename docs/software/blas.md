# BLAS
NOT RECOMMENDED check app-libs.md on how to build blas
## Description

HeroSDK proposes a custom OpenBLAS library.

## Compile

Compile OpenBLAS in its own directory:

```bash
cd $HERO_ROOT/apps/omp/OpenBLAS
make HERO_HOST=sg2042 HERO_DEVICE=carfield_snitch_cluster -f Makefile.hero all 2>&1 
```

Install the library locally

```bash
make HERO_HOST=sg2042 HERO_DEVICE=carfield_snitch_cluster -f Makefile.hero install 2>&1 
```

This command will create a dedicated pkgconfig file under `install/lib/pkgconfig`. In order to use OpenBLAS with other projects like Numpy, make sure to add your installation to the `$PKG_CONFIG_PATH`.

```bash
export PKG_CONFIG_PATH=$HERO_ROOT/apps/omp/OpenBLAS/install/lib/pkgconfig/:$PKG_CONFIG_PATH
```

## Try it out

You can compile a simple C application to see if this works.

```bash
cd apps/omp/blas/gemm
make HERO_HOST=sg2042 HERO_DEVICE=carfield_snitch_cluster all
```
