# local.mk - Package override file for Buildroot
# This will be included after all package .mk files are loaded

# Override host-binutils to add a post-install hook

define HOST_BINUTILS_POST_INSTALL_COPY_TOOLCHAIN
    @echo "Copying binutils to separate toolchain directory..."
    mkdir -p $(HOST_DIR)/bin_toolchain
    # Copy binutils binaries
    for tool in addr2line ar as c++filt elfedit gprof ld ld.bfd ld.gold nm objcopy objdump ranlib readelf size strings strip; do \
        if [ -f $(HOST_DIR)/bin/$(GNU_TARGET_NAME)-$$tool ]; then \
            cp -p $(HOST_DIR)/bin/$(GNU_TARGET_NAME)-$$tool $(HOST_DIR)/bin_toolchain; \
        fi; \
    done
endef
HOST_BINUTILS_POST_INSTALL_HOOKS += HOST_BINUTILS_POST_INSTALL_COPY_TOOLCHAIN

# Override host-gcc-final to add a post-install hook

define HOST_GCC_FINAL_POST_INSTALL_COPY_TOOLCHAIN
    @echo "Copying GCC to separate toolchain directory..."
    mkdir -p $(HOST_DIR)/bin_toolchain
    # Copy GCC binaries
    for tool in gcc g++ cpp gcov gcov-dump gcov-tool; do \
        if [ -f $(HOST_DIR)/bin/$(GNU_TARGET_NAME)-$$tool ]; then \
            cp -p $(HOST_DIR)/bin/$(GNU_TARGET_NAME)-$$tool $(HOST_DIR)/bin_toolchain; \
        fi; \
    done
endef
HOST_GCC_FINAL_POST_INSTALL_HOOKS += HOST_GCC_FINAL_POST_INSTALL_COPY_TOOLCHAIN

