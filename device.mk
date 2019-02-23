#
# Copyright (C) 2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

DEVICE_PATH := device/oppo/A1601

# Vendor
$(call inherit-product, vendor/oppo/A1601/A1601-vendor.mk)

# Manifest
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/manifest.xml:system/vendor/manifest.xml

# Storage
PRODUCT_PACKAGES += \
    e2fsck \
    mke2fs

# Boot
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/rootdir/init.mt6755.rc:root/init.mt6755.rc \
    $(DEVICE_PATH)/rootdir/init.mt6755.usb.rc:root/init.mt6755.usb.rc \
    $(DEVICE_PATH)/rootdir/ueventd.mt6755.rc:root/ueventd.mt6755.rc
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/rootdir/fstab.mt6755:root/fstab.mt6755

# Permissions
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.xml \
    frameworks/native/data/etc/handheld_core_hardware.xml:system/etc/permissions/handheld_core_hardware.xml
