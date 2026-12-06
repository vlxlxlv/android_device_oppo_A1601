#
# Copyright (C) 2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_DEVICE),A1601)
include $(call all-makefiles-under,$(LOCAL_PATH))

VENDOR_FIRMWARE_SYMLINK := $(TARGET_OUT_VENDOR)/firmware
$(VENDOR_FIRMWARE_SYMLINK): $(LOCAL_INSTALLED_MODULE)
	@echo "Symlink: $@ -> etc/firmware"
	@mkdir -p $(dir $@)
	@rm -rf $@
	$(hide) ln -sf etc/firmware $@

ALL_DEFAULT_INSTALLED_MODULES += $(VENDOR_FIRMWARE_SYMLINK)
endif
