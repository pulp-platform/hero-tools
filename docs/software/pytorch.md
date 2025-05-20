# Pytorch 
NOT RECOMMENDED check app-libs.md on how to build pytorch
## Description
It is possible to build Pytorch using the HeroSDK custom OpenBLAS library.

## Compile

### Prerequisites

First follow the instructions in [blas.md] and [numpy.md] to build OpenBLAS and numpy.

Then go somewhere and clone the pytorch source. Make sure to checkout a release tag.

```bash
cd [somewhere]
git clone --recursive https://github.com/pytorch/pytorch.git
cd pytorch
git checkout tags/v.2.6.0
git submodule sync
git submodule update --init --recursive
```

 Pytorch depends on lintrunner which depends on maturin which depends on ring. The ring version(v0.16.20) it uses(as of 07.04.2025) does not yet have support for RISCV architectures. As a fix for comment out lintrunner in `requirements.txt` Then:

>**Note:** If you are in a shell environment where you have previously sourced `$HERO_ROOT/scripts/setenv.sh` installing the requirements wont work. Some environemnt variable seems to cause a problem where `Python.h` cannot be found anymore (which is required by numpy). In that case do the next step in a fresh shell environment vairable

Export the follwing environment variables. They are needed because the shared libraries will be loaded at runtime.

```bash
export HERO_ROOT=/path/to/your/hero-tools/folder
export LD_LIBRARY_PATH=$HERO_ROOT/sw/libhero/lib:$HERO_ROOT/sw/libomp/lib:$HERO_ROOT/apps/omp/OpenBLAS/install/lib:${LD_LIBRARY_PATH}
```


Create a python(version > 3.9) venv and install the required dependecies. **Note:** Make sure to use the custom numpy.
```bash
python3 -m venv ./venv_hero_pytorch
source ./venv_hero_pytorch/bin/activate
pip install /path/to/custom/numpy/dist/numpy-2.3.0.dev0-cp311-cp311-linux_riscv64.whl
pip install -r requirements.txt
```


### Building pytorch

in addition to the ones above also export the follwing environment variables:

```bash
export CMAKE_PREFIX_PATH=$HERO_ROOT/apps/omp/OpenBLAS/install/lib/:$CMAKE_PREFIX_PATH
```

To build pytorch:

```bash
REL_WITH_DEB_INFO=1 USE_CUDA=0 BLAS=OpenBLAS USE_OPENMP=1 USE_NNPACK=0 USE_MKLDNN=0 USEFBGEMM=0 CMAKE_POLICY_VERSION_MINIMUM=3.5 python3 setup.py develop
```
> Note: CMAKE_POLICY_VERSION_MINIMUM=3.5 is there due to [this](https://github.com/eclipse-ecal/ecal/issues/2041). It can be removed if a cmake version \<4.0.0 is used.


Check if it links to the correct blas library

```bash
ldd $(PYTORCH_DIR)torch/lib/libtorch.so |grep -i blas
```
