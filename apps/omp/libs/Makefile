HERO_DEVICE ?= unknown
HERO_HOST   ?= unknown
HERO_ROOT   ?=

# Note: The venvs used for building Numpy and Pytorch will not be updated or install new dependencies after the first time.	

.PHONY: help
help: 
	@echo "Makefile for OpenBLAS, Numpy and Pytorch to be used with HeroSDK"

-include $(HERO_ROOT)/apps/omp/common/default.mk


################
#   OpenBLAS   #
################
.PHONY: openblas openblas-build openblas-install openblas-clean openblas-clean-hero

OPENBLAS_DIR := $(HERO_ROOT)/apps/omp/libs/OpenBLAS
OPENBLAS_INSTALL_DIR := $(OPENBLAS_DIR)/install

OPENBLAS_ARGS := TARGET=RISCV64_GENERIC 
OPENBLAS_ARGS += HOSTCC=gcc
OPENBLAS_ARGS += CC=clang
OPENBLAS_ARGS += FC= 
OPENBLAS_ARGS += ONLY_CBLAS=0 
OPENBLAS_ARGS += SMP= 
OPENBLAS_ARGS += NO_LAPACK=1 
OPENBLAS_ARGS += NO_STATIC=1 
OPENBLAS_ARGS += NO_SHARED=

# TODO Might brake compilation on milkv, was not needed there but is required for cross compilation
CRTS = $(foreach crt,crtbeginS.o crti.o crtendS.o crtn.o,-Wl,$(RISCV)/lib64/gcc/riscv64-buildroot-linux-gnu/13.3.0/$(crt))

openblas: openblas-build openblas-install

openblas-build:
	$(MAKE) -C $(OPENBLAS_DIR) \
	$(OPENBLAS_ARGS) \
	CFLAGS_HERO="$(CFLAGS)" \
	CFLAGS_HERO_OMP="$(CFLAGS_OMP)" \
	LDFLAGS="$(LDFLAGS) -nostartfiles $(CFLAGS_OMP)" \
	COB_HERO_TARGETS="$(COB_TARGETS)" \
	all
	
openblas-install: openblas-build
	mkdir -p $(OPENBLAS_INSTALL_DIR)
	$(MAKE) -C ./OpenBLAS \
	$(OPENBLAS_ARGS) \
	CFLAGS_HERO="$(CFLAGS)" \
	CFLAGS_HERO_OMP="$(CFLAGS_OMP)" \
	LDFLAGS="$(LDFLAGS) -nostartfiles $(CFLAGS_OMP)" \
	COB_HERO_TARGETS="$(COB_TARGETS)" \
	PREFIX="./install" \
	install
	# Create a dedicated pkgconfig file
	sed 's/Name: openblas/Name: openblas_hero/g' $(OPENBLAS_INSTALL_DIR)/lib/pkgconfig/openblas.pc > $(OPENBLAS_INSTALL_DIR)/lib/pkgconfig/openblas_hero.pc

openblas-clean:
	$(MAKE) -C $(OPENBLAS_DIR) clean

# This removes only the .ll files. 
# If you are doing work on HERO, it is often not necessary to clean the whole OpenBLAS directory,
# and is enough if only the hero specific kernels are removed.
openblas-clean-hero:
	cd $(OPENBLAS_DIR) && rm -rf *.ll


################
#   Numpy   #
################
.PHONY: numpy numpy-build

NUMPY_DIR := $(HERO_ROOT)/apps/omp/libs/numpy
VENV_NUMPY_PYTHON = $(NUMPY_DIR)/venv/bin/python3

LD_LIBRARY_PATH := $(HERO_ROOT)/sw/libhero/lib:$(HERO_ROOT)/sw/libomp/lib:$(OPENBLAS_INSTALL_DIR)/lib:${LD_LIBRARY_PATH}
PKG_CONFIG_PATH := $(OPENBLAS_INSTALL_DIR)/lib/pkgconfig/:$(PKG_CONFIG_PATH)

export LD_LIBRARY_PATH
export PKG_CONFIG_PATH

numpy: $(NUMPY_DIR)/venv numpy-build

$(NUMPY_DIR)/venv:
	python3 -m venv $(NUMPY_DIR)/venv && \
	$(VENV_NUMPY_PYTHON) -m pip install -r $(NUMPY_DIR)/requirements/build_requirements.txt && \
	$(VENV_NUMPY_PYTHON) -m pip install patchelf

numpy-build:
#TODO Find a better way. the setenv.sh script prepends linux-gcc and clang to the path which dont have the Pytohn.h header needed to build numpy
# export PATH=/home/msc25f15/.local/bin:/home/msc25f15/bin:/usr/lib64/ccache:/home/msc25f15/.cargo/bin:/usr/local/bin:/usr/bin:/usr/local/sbin:/usr/sbin 
	cd $(NUMPY_DIR) && \
	source venv/bin/activate && \
	python3 -m build --no-isolation --wheel -Csetup-args="-Dblas=openblas_hero" -Csetup-args="-Dlapack=none" -Csetup-args="-Dbuildtype=debug"

NUMPY_WHEEL = $(shell ls $(NUMPY_DIR)/dist/ | grep -E 'numpy-.*.whl')

numpy-clean:

################
#   Pytorch   #
################
PYTORCH_DIR := ./pytorch
VENV_PYTORCH_PYTHON := $(PYTORCH_DIR)/venv/bin/python3

.PHONY: pytorch pytorch-build

pytorch: $(PYTORCH_DIR)/venv pytorch-build

$(PYTORCH_DIR)/venv:
	python3 -m venv $(PYTORCH_DIR)/venv && \
	$(VENV_PYTORCH_PYTHON) -m pip install $(NUMPY_DIR)/dist/$(NUMPY_WHEEL) && \
	$(VENV_PYTORCH_PYTHON) -m pip install -r $(PYTORCH_DIR)/requirements.txt
	
CMAKE_PREFIX_PATH := $(OPENBLAS_INSTALL_DIR)/lib/:$(CMAKE_PREFIX_PATH)
export CMAKE_PREFIX_PATH

pytorch-build: 
	cd $(PYTORCH_DIR) && \
	source venv/bin/activate && \
	USE_CUDA=0 BLAS=OpenBLAS USE_OPENMP=1 USE_NNPACK=0 USE_MKLDNN=0 USEFBGEMM=0 CMAKE_POLICY_VERSION_MINIMUM=3.5 python3 setup.py develop --cmake

pytorch-clean:
	cd $(PYTORCH_DIR) && \
	source venv/bin/activate && \
	python3 setup.py clean

