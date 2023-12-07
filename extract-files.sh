#!/bin/bash
#
# Copyright (C) 2016 The CyanogenMod Project
# Copyright (C) 2017-2020 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

set -e

DEVICE=A1601
VENDOR=oppo

# Load extract_utils and do some sanity checks
MY_DIR="${BASH_SOURCE%/*}"
if [[ ! -d "${MY_DIR}" ]]; then MY_DIR="${PWD}"; fi

ANDROID_ROOT="${MY_DIR}/../../.."

HELPER="${ANDROID_ROOT}/tools/extract-utils/extract_utils.sh"
if [ ! -f "${HELPER}" ]; then
    echo "Unable to find helper script at ${HELPER}"
    exit 1
fi
source "${HELPER}"

# Default to sanitizing the vendor folder before extraction
CLEAN_VENDOR=true

KANG=
SECTION=

while [ "${#}" -gt 0 ]; do
    case "${1}" in
        -n | --no-cleanup )
                CLEAN_VENDOR=false
                ;;
        -k | --kang )
                KANG="--kang"
                ;;
        -s | --section )
                SECTION="${2}"; shift
                CLEAN_VENDOR=false
                ;;
        * )
                SRC="${1}"
                ;;
    esac
    shift
done

if [ -z "${SRC}" ]; then
    SRC="adb"
fi

function rename_symbols() {
    local target="$1"
    shift
    local map_file
    map_file=$(mktemp)
    printf '%s\n' "$@" > "${map_file}"
    "${PATCHELF}" --page-size 4096 --rename-dynamic-symbols "${map_file}" "${target}"
    rm -f "${map_file}"
}

function blob_fixup() {
    case "${1}" in
        vendor/lib/libgui_ext.so | \
        vendor/lib/libui_ext.so)
            "${PATCHELF}" --page-size 4096 --add-needed "mtkui.so" "${2}"
            ;;
        vendor/lib/egl/libGLES_mali.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_atomic.so" "${2}"
            ;;
        vendor/lib/libgpu_aux.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_atomic.so" "${2}"
            ;;
        vendor/lib64/egl/libGLES_mali.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_atomic.so" "${2}"
            ;;
        vendor/lib64/libgpu_aux.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_atomic.so" "${2}"
            ;;
        vendor/lib/libaudiocomponentengine.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/libaudiocomponentengine.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib/hw/gralloc.mt6755.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/hw/gralloc.mt6755.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib/hw/audio.primary.mt6755.so)
            "${PATCHELF}" "--page-size" "4096" "--add-needed" "libshim_atomic.so" "--add-needed" "mtklog.so" "${2}"
            ;;
    esac
}

# Initialize the helper
setup_vendor "${DEVICE}" "${VENDOR}" "${ANDROID_ROOT}" false "${CLEAN_VENDOR}"

extract "${MY_DIR}/proprietary-files.txt" "${SRC}" ${KANG} --section "${SECTION}"

"${MY_DIR}/setup-makefiles.sh"
