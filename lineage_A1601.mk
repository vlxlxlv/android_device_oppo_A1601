#
# Copyright (C) 2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Inherit some common Lineage stuff.
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

# Inherit from A1601 device
$(call inherit-product, device/oppo/A1601/device.mk)

BOARD_VENDOR := OPPO
PRODUCT_NAME := lineage_A1601
PRODUCT_DEVICE := A1601
PRODUCT_MANUFACTURER := OPPO
PRODUCT_BRAND := OPPO
PRODUCT_MODEL := A1601

PRODUCT_GMS_CLIENTID_BASE := android-oppo
PRODUCT_SYSTEM_NAME := A1601
PRODUCT_SYSTEM_DEVICE := A1601

PRODUCT_RELEASE_NAME := A1601
PRODUCT_RESTRICT_VENDOR_FILES := false
PRODUCT_SHIPPING_API_LEVEL := 22
PRODUCT_USE_DYNAMIC_PARTITIONS := false
TARGET_BOOT_ANIMATION_RES := 720
