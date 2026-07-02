################################################################################
#
# libhero
#
################################################################################

LIBHERO_VERSION = custom
LIBHERO_LICENSE = Apache-2.0
LIBHERO_SITE = $(HERO_ROOT)/sw/libhero
LIBHERO_SITE_METHOD = local
LIBHERO_DEPENDENCIES = libffi elfutils

LIBHERO_HERO_HOST = $(call qstrip,$(BR2_PACKAGE_LIBHERO_HERO_HOST))
LIBHERO_HERO_DEVICE = $(call qstrip,$(BR2_PACKAGE_LIBHERO_HERO_DEVICE))

define LIBHERO_BUILD_CMDS
	$(MAKE) -C $(HERO_ROOT)/sw/libhero CROSS_COMPILE=$(TARGET_CROSS) HERO_HOST=$(LIBHERO_HERO_HOST) HERO_DEVICE=$(LIBHERO_HERO_DEVICE) all
	$(MAKE) -C $(HERO_ROOT)/sw/libllvm CROSS_COMPILE=$(TARGET_CROSS) all
	$(MAKE) -C $(HERO_ROOT)/sw/libomp CROSS_COMPILE=$(TARGET_CROSS) HERO_HOST=$(LIBHERO_HERO_HOST) HERO_DEVICE=$(LIBHERO_HERO_DEVICE) all
endef

define LIBHERO_INSTALL_TARGET_CMDS
	mkdir -p $(TARGET_DIR)/usr/lib
	cp -dpf $(HERO_ROOT)/sw/libhero/lib/*.so $(TARGET_DIR)/usr/lib/
	cp -dpf $(HERO_ROOT)/sw/libomp/lib/*.so $(TARGET_DIR)/usr/lib/
endef

ifndef HERO_INSTALL
$(error HERO_INSTALL is not set, please source scripts/setenv.sh from the the root)
endif

ifndef HERO_ROOT
$(error HERO_ROOT is not set, please execute me from the root of the repository)
endif

$(eval $(generic-package))
