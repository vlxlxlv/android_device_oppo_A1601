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

# Display & Graphics
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := xhdpi
PRODUCT_AAPT_PREBUILT_DPI := xhdpi hdpi
PRODUCT_PACKAGES += \
    hwcomposer.mt6755 \
    libgralloc_extra \
    libion \
    libutilscallstack \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.allocator@2.0-service \
    android.hardware.graphics.composer@2.1-impl \
    android.hardware.graphics.composer@2.1-service \
    android.hardware.graphics.mapper@2.0-impl

# Memtrack HIDL
PRODUCT_PACKAGES += \
    android.hardware.memtrack@1.0-impl \
    android.hardware.memtrack@1.0-service
