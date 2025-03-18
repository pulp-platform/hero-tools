# Occamy

## Platform

Carfield is a mixed-criticality platform built around Cheshire, with a number of safety/security and predictability features. You can find more informations on the [Github Repository](https://github.com/pulp-platform/carfield).

## Building the device runtime

> __Note:__ Make sure that you previously compiled the cross-compilers and host runtimes.

### Compiling the device runtime for Snitch

The device runtime (Snitch runtime) contains the device functions used in the device kernels. In order to build heterogeneous applications, you will need to link these applications against the device runtimes.

```bash
# Make sure you sourced setenv.sh first
cd $HERO_ROOT
make hero-carfield-snitch-sw-all
```

### Compiling the device runtime for Spatz

> __Note:__ This does not work yet on Milk-V due to the necessity of using a custom LLVM for Spatz.

```bash
# Make sure you sourced setenv.sh first
cd $HERO_ROOT
make hero-carfield-spatz-sw-all
```

### Compiling a heterogeneous application

You can go back to [Getting Started](../gs.md) to build an example application.
