# Application libraries

## Description

HeroSDK proposes a custom OpenBLAS library, as well as numpy and pytorch built from source and linked against the custom OpenBLAS.

## Compile

They are located in `$(HERO_ROOT)/apps/omp/libs/`

A Makefile is available to help build them.

Before compiling the libraries make sure to have sourced the setenv.sh script and to have executed `git submodule --init --recursive` at least once.

```
make -C $HERO_ROOT/apps/omp/libs HERO_HOST=[host] HERO_DEVICE =[device] openblas
make -C $HERO_ROOT/apps/omp/libs HERO_HOST=[host] HERO_DEVICE =[device] numpy
make -C $HERO_ROOT/apps/omp/libs HERO_HOST=[host] HERO_DEVICE =[device] pytorch
```

> Note: ATM it is required to build them manually one after another in the order outlined above. The Makefile does not handle this dependcy for now.

You can then use pytorch or numpy by using the python `venv` located in the `pytorch` folder.
