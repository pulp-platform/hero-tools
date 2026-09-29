# Avoid surprises by disabling default rules
MAKEFLAGS += --no-builtin-rules
.SUFFIXES:

THIS_PATH := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
EXTERNAL_PATH := $(THIS_PATH)

OUTPUT_BASEDIR = $(THIS_PATH)/output
OUTPUT_BOARDNAME = $(basename $(notdir $@))
OUTPUT_DIR = $(OUTPUT_BASEDIR)/$(OUTPUT_BOARDNAME)

BUILDROOT_PATH = $(THIS_PATH)/pulp-linux/buildroot

MAKE_BUILDROOT = $(MAKE) -C $(BUILDROOT_PATH) BR2_EXTERNAL=$(EXTERNAL_PATH)/pulp-linux:$(EXTERNAL_PATH)

# %: $(EXTERNAL_PATH)/configs/%
# 		$(MAKE_BUILDROOT) O=$(OUTPUT_DIR) $@

output/% $(OUTPUT_BASEDIR)/%: $(EXTERNAL_PATH)/pulp-linux/configs/%_defconfig $(BUILDROOT_PATH)/.stamp_patched
	$(MAKE_BUILDROOT) O=$(OUTPUT_DIR) $(basename $(notdir $@))_defconfig

output/% $(OUTPUT_BASEDIR)/%: $(EXTERNAL_PATH)/configs/%_defconfig $(BUILDROOT_PATH)/.stamp_patched
	$(MAKE_BUILDROOT) O=$(OUTPUT_DIR) $(basename $(notdir $@))_defconfig

output/hero-carfield-cmo $(OUTPUT_BASEDIR)/hero-carfield-cmo: $(EXTERNAL_PATH)/configs/hero-carfield-cmo.fragment $(EXTERNAL_PATH)/pulp-linux/configs/carfield-cmo_defconfig $(BUILDROOT_PATH)/.stamp_patched
	$(MAKE_BUILDROOT) O=$(OUTPUT_DIR) carfield-cmo_defconfig
	$(THIS_PATH)/pulp-linux/buildroot/support/kconfig/merge_config.sh -m -O $(OUTPUT_DIR) \
		$(OUTPUT_DIR)/.config \
		$(EXTERNAL_PATH)/configs/hero-carfield-cmo.fragment
	$(MAKE_BUILDROOT) O=$(OUTPUT_DIR) olddefconfig
	[[ ! -L output/hero-carfield-cmo/local.mk ]] && ln -s `realpath local.mk` output/hero-carfield-cmo/local.mk || true

$(BUILDROOT_PATH)/.stamp_patched:
	[[ -f $(BUILDROOT_PATH)/.stamp_patched ]] || git -C $(BUILDROOT_PATH) am $(EXTERNAL_PATH)/buildroot_patches/*.patch
