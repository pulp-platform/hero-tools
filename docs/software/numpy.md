# Numpy
NOT RECOMMENDED check app-libs.md on how to build numpy
## Description

It is possible to compile Numpy with the HeroSDK custom OpenBLAS library.

## Building numpy
### Prerequisites

Go someplace and clone numpy:

```bash
cd [someplace]
git clone git@github.com:numpy/numpy.git
cd numpy
git submodule update --init --recursive
```

Make sure that you have installed the custom OpenBLAS (or go to [blas.md])

export the follwing environment variables so that numpy will use the custom OpenBLAS during build. 

```bash
export HERO_ROOT=/path/to/your/hero-tools/folder
export PKG_CONFIG_PATH=$HERO_ROOT/apps/omp/OpenBLAS/install/lib/pkgconfig/:$PKG_CONFIG_PATH
export LD_LIBRARY_PATH=$HERO_ROOT/sw/libhero/lib:$HERO_ROOT/sw/libomp/lib:$HERO_ROOT/apps/omp/OpenBLAS/:${LD_LIBRARY_PATH}
```
>**Note:** Some env variable from heros setenv script messes with the python headers. Make sure to be in a clean shell environment.  

Now you can create a custom Python venv inside the numpy directory and install the build dependecies:

```bash
python3 -m venv ./venv_hero_numpy
source ./venv_hero_numpy/bin/activate
python -m pip install -r requirements/build_requirements.txt
python -m pip install patchelf
```

### Compiling numpy


Now you can build numpy. The easiest way is to create a wheel.  
This will create a file along the lines of `numpy-2.3.0.dev0-cp311-cp311-linux_riscv64.whl` in `dist/`.

```bash
python -m build --no-isolation --wheel -Csetup-args="-Dblas=openblas_hero" -Csetup-args="-Dlapack=none" -Csetup-args="-Dbuildtype=debug"
```

You can also build numpy using it's own build system called `spin`, if you want to do development on numpy

```bash
spin build --prefix=`realpath ./venv_hero_numpy` --verbose -- -Dblas=openblas_hero -Dlapack=none -Dbuildtype=debug
ninja -C build install
```

For more information on building numpy check the numpy [docs](https://numpy.org/devdocs/building/index.html) on building from source.


### Using numpy

If numpy was built using `spin` it can be directly used from the `venv_hero_numpy`

If a wheel was built you need to install it in order to use it.  
This can be done in any active venv.

```bash
pip install /path/to/numpy/dist/numpy-2.3.0.dev0-cp311-cp311-linux_riscv64.whl
```


Now use it, for example to do a gemm:

```bash
cd $HERO_ROOT/apps/omp/py
export LD_LIBRARY_PATH=$HERO_ROOT/sw/libhero/lib:$HERO_ROOT/sw/libomp/lib:$HERO_ROOT/apps/omp/OpenBLAS:${LD_LIBRARY_PATH}
python gemm.py
```

> **Note:** If importing numpy fails with "*cannot import name 'version' from partially initialized module 'numpy'*", make sure that you are outside the numpy directory when you try to import numpy!


If you want to check which BLAS library your wheel links against:

```bash
unzip dist/numpy-2.3.0.dev0-cp311-cp311-linux_riscv64.whl -d inspect_numpy_wheel
cat inspect_numpy_wheel/numpy/__config__.py 
```

It should contain something like this
```
"Build Dependencies": {
    "blas": {
      "name": "openblas_hero",
      "found": true,
      "version": "0.3.27.dev",
      "detection method": "pkgconfig",
      "include directory": "./install/include",
      "lib directory": "./install/lib",
      "openblas configuration": "USE_64BITINT= DYNAMIC_ARCH= DYNAMIC_OLDER= NO_CBLAS= NO_LAPACK=1 NO_LAPACKE=1 NO_AFFINITY=1 USE_OPENMP= RISCV64_GENERIC MAX_THREADS=64",
      "pc file directory": "/scratch/msc25f15/hero-tools/apps/omp/OpenBLAS/install/lib/pkgconfig"
    },
    "lapack": {
      "name": "none"
    }
 }
```


>**Note:** This is only at build time. Since this is dynamically linked, it can change at runtime. For example if `LD_LIBRARY_PATH` points to a different one.