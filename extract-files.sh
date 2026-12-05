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
        vendor/lib/libCustomFeature.so | \
        vendor/lib/libcam.camnode.so | \
        vendor/lib/libcam.camshot.so | \
        vendor/lib/libcam.client.so | \
        vendor/lib/libcam.device1.so | \
        vendor/lib/libcam.device3.so | \
        vendor/lib/libcam.hal3a.v3.so | \
        vendor/lib/libcam.halsensor.so | \
        vendor/lib/libcam.iopipe.so | \
        vendor/lib/libcam.sdkclient.so | \
        vendor/lib/libcam.utils.cpuctrl.so | \
        vendor/lib/libcam.utils.sensorlistener.so | \
        vendor/lib/libcam3_app.so | \
        vendor/lib/libcam3_hwnode.so | \
        vendor/lib/libcam3_hwpipeline.so | \
        vendor/lib/libcam3_pipeline.so | \
        vendor/lib/libcam3_utils.so | \
        vendor/lib/libcamdrv.so | \
        vendor/lib/libcameracustom.so | \
        vendor/lib/libfeatureio.so | \
        vendor/lib/libfeatureiodrv.so | \
        vendor/lib/libhdrproc.so | \
        vendor/lib/libimageio.so | \
        vendor/lib/libimageio_plat_drv.so | \
        vendor/lib/libmmsdkservice.feature.so | \
        vendor/lib/libmmsdkservice.so | \
        vendor/lib/libmtk_mmutils.so | \
        vendor/lib/libMtkOmxVenc.so | \
        vendor/lib/libgui_ext.so | \
        vendor/lib/libui_ext.so)
            "${PATCHELF}" --page-size 4096 --add-needed "mtkui.so" "${2}"
            ;;
        vendor/lib/libSwJpgCodec.so)
            rename_symbols "${2}" "jpeg_destroy_decompress jpeg_destroy_decompress_MTK" "jpeg_read_header jpeg_read_header_MTK" "jpeg_start_decompress jpeg_start_decompress_MTK" "jpeg_finish_decompress jpeg_finish_decompress_MTK" "jpeg_read_scanlines jpeg_read_scanlines_MTK" "jpeg_std_error jpeg_std_error_MTK" "jpeg_CreateDecompress jpeg_CreateDecompress_MTK" "jpeg_destroy jpeg_destroy_MTK"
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
        vendor/bin/volte_stack)
            "${PATCHELF}" --page-size 4096 --add-needed "libmtk_ims_bionic.so" "${2}"
            ;;
        vendor/bin/volte_ua)
            "${PATCHELF}" --page-size 4096 --add-needed "libmtk_ims_bionic.so" "${2}"
            ;;
        vendor/lib/libmal_datamngr.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libmtk_ims_ifc.so" "${2}"
            ;;
        vendor/lib64/libmal_datamngr.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libmtk_ims_ifc.so" "${2}"
            ;;
        vendor/lib/libvtmal.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_ims_vt.so" "${2}"
            "${PATCHELF}" --remove-needed "libskia.so" "${2}"
            ;;
        vendor/lib/libsink.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_ims_vt.so" "${2}"
            ;;
        vendor/lib/libsource.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_ims_vt.so" "${2}"
            ;;
        vendor/lib/libcomutils.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_ims_vt.so" "${2}"
            ;;
        vendor/bin/mtkmal)
            "${PATCHELF}" --page-size 4096 --add-needed "libmtk_ims_sockets.so" "${2}"
            ;;
        vendor/bin/volte_imcb)
            "${PATCHELF}" --page-size 4096 --add-needed "libmtk_ims_sockets.so" "${2}"
            ;;
        vendor/lib/libJpgEncPipe.so)
            "${PATCHELF}" "--page-size" "4096" "--add-needed" "mtkui.so" "--add-needed" "libshim_jpeg.so" "${2}"
            ;;
        vendor/lib/libcam.camadapter.so)
            "${PATCHELF}" --page-size 4096 --add-needed "mtkui.so" "${2}"
            "${PATCHELF}" --remove-needed "libskia.so" "${2}"
            ;;
        vendor/lib/libcam_utils.so)
            "${PATCHELF}" "--page-size" "4096" "--add-needed" "mtkui.so" "--add-needed" "libutilscallstack.so" "${2}"
            ;;
        vendor/lib/libpqservice.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_binder.so" "${2}"
            "${PATCHELF}" --page-size 4096 --add-needed "mtklog.so" "${2}"
            ;;
        vendor/lib64/libpqservice.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libshim_binder.so" "${2}"
            "${PATCHELF}" --page-size 4096 --add-needed "mtklog.so" "${2}"
            ;;
        vendor/lib/libaudiocomponentengine.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib/libmtkcam_stdutils.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib/mtk-rilproxy.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/libaudiocomponentengine.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/libcam_utils.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/libmtkcam_stdutils.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/mtk-rilproxy.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib/hw/gralloc.mt6755.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/hw/gralloc.mt6755.so)
            "${PATCHELF}" --page-size 4096 --add-needed "libutilscallstack.so" "${2}"
            ;;
        vendor/lib64/libcam.camadapter.so)
            "${PATCHELF}" --remove-needed "libskia.so" "${2}"
            "${PATCHELF}" --page-size 4096 --replace-needed "libperfservicenative.so" "libshim_perf.so" "${2}"
            ;;
        vendor/lib/libimsma_rtp.so)
            "${PATCHELF}" --remove-needed "libskia.so" "${2}"
            ;;
        vendor/lib/libimsma_socketwrapper.so)
            "${PATCHELF}" --remove-needed "libskia.so" "${2}"
            ;;
        vendor/bin/mtk_agpsd)
            rename_symbols "${2}" "SSLv3_client_method TLS_client_method" "SSLv3_server_method TLS_server_method"
            ;;
        vendor/lib/hw/audio.primary.mt6755.so)
            "${PATCHELF}" "--page-size" "4096" "--add-needed" "libshim_atomic.so" "--add-needed" "mtklog.so" "${2}"
            ;;
        vendor/lib/libMtkOmxVdec.so)
            "${PATCHELF}" --page-size 4096 --add-needed "mtkui.so" "${2}"
            "${PATCHELF}" --remove-needed "libstagefright.so" "${2}"
            ;;
    esac
}

# Initialize the helper
setup_vendor "${DEVICE}" "${VENDOR}" "${ANDROID_ROOT}" false "${CLEAN_VENDOR}"

extract "${MY_DIR}/proprietary-files.txt" "${SRC}" ${KANG} --section "${SECTION}"

"${MY_DIR}/setup-makefiles.sh"
