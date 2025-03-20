# Numpy

## Description

It is possible to compile Numpy with the HeroSDK custom OpenBLAS library.

## Compile

Go someplace and clone numpy:

```bash
cd [someplace]
git clone git@github.com:numpy/numpy.git
cd numpy
git submodule update --init --recursive
```

Make sure that you have installed the custom OpenBLAS (or go to [blas.md]), and add its path to the `$PKG_CONFIG_PATH`.

```bash
export PKG_CONFIG_PATH=$HERO_ROOT/apps/omp/OpenBLAS/install/lib/pkgconfig/:$PKG_CONFIG_PATH
```

Now you can create a custom Python venv inside the numpy directory:

```bash
python3 -m venv ./venv_hero_numpy
source ./venv_hero_numpy/bin/activate
python -m pip install -r requirements/build_requirements.txt
```

Now build Numpy (numpy uses its own build system called `spin`).

```bash
spin build --prefix=`realpath ./venv_hero_numpy` --verbose -- -Dblas=openblas_hero -Dlapack=none -Dbuildtype=debug
ninja -C build install
```

Finally try it out,

```bash
cd $HERO_ROOT/apps/omp/py
export LD_LIBRARY_PATH=$HERO_ROOT/sw/libhero/lib:$HERO_ROOT/sw/libomp/lib:$HERO_ROOT/apps/omp/OpenBLAS:${LD_LIBRARY_PATH}
python gemm.py
```

> **Note:** If importing numpy fails with "*cannot import name 'version' from partially initialized module 'numpy'*", make sure that you are outside the numpy directory when you try to import numpy!
