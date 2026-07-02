################################################################################
#
# carfield_driver
#
################################################################################

CARFIELD_DRIVER_VERSION = 1.0
CARFIELD_DRIVER_LICENSE = GPL-2.0-only
CARFIELD_DRIVER_SITE = $(BR2_EXTERNAL_HERO_LINUX_PATH)/../sw/hero-driver
CARFIELD_DRIVER_SITE_METHOD = local
CARFIELD_DRIVER_MODULE_SUBDIRS = carfield

$(eval $(kernel-module))
$(eval $(generic-package))
