#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

from extract_utils.fixups_blob import (
    blob_fixup,
    blob_fixups_user_type,
)

from extract_utils.fixups_lib import (
    lib_fixups,
)

from extract_utils.main import (
    ExtractUtils,
    ExtractUtilsModule,
)

namespace_imports = [
    'device/amlogic/gx-common',
]

blob_fixups: blob_fixups_user_type = {
    'vendor/lib/hw/audio.primary.amlogic.so': blob_fixup()
        .add_needed('libbluetooth_audio_session_aidl_shim.so')
        .binary_regex_replace(
            b'BluetoothAudioSession14GetAudioConfigEv',
            b'BluetoothAudioSession14GetAudioConfV3Ev',
        )
        .replace_needed('android.hardware.bluetooth.audio-V3-ndk.so', 'android.hardware.bluetooth.audio-V6-ndk.so'),
    'vendor/lib/hw/hwcomposer.amlogic.so': blob_fixup()
        .add_needed('libamgralloc_ext_shim.so')
        .add_needed('libui_shim.so'),
    'vendor/lib/libmeson_display_service.so': blob_fixup()
        .add_needed('libbase_shim.so')
        .add_needed('libui_shim.so'),
    # Decode YCbCr_420_888 as NV21, the layout gralloc gives that format
    'vendor/lib/libcodec2_aml_video_decoder.so': blob_fixup()
        .binary_regex_replace(
            b'\x23\x00\x00\x00\x00\x00\x00\x00\x23\x00\x00\x00\x00\x00\x00\x00'
            b'NV12\x00\x00\x00\x00\x05\x30\x02\x00',
            b'\x23\x00\x00\x00\x00\x00\x00\x00\x23\x00\x00\x00\x00\x00\x00\x00'
            b'NV21\x00\x00\x00\x00\x18\x38\x02\x00',
        ),
    # Count GPU_SAMPLED_IMAGE as a GPU consumer, not only GPU_DATA_BUFFER
    (
        'vendor/lib/hw/android.hardware.graphics.allocator@4.0-impl-arm.so',
        'vendor/lib/hw/android.hardware.graphics.mapper@4.0-impl-arm.so',
    ): blob_fixup()
        .binary_regex_replace(
            b'\x11\x44\xcc\x18\x5f\xea\xc9\x11\x22\xd4',
            b'\x11\x44\xcc\x18\x19\xf0\x01\x2f\x22\xd1',
        ),
    'vendor/lib/libamlaudiohal@7.0.so': blob_fixup()
        .replace_needed('android.media.audio.common.types-V2-cpp.so', 'android.media.audio.common.types-V6-cpp.so')
        .remove_needed('libaudiofoundation.so'),
    'vendor/lib/libcodec2_aml_video_decoder.so': blob_fixup()
        .replace_needed('libchrome.so', 'libchrome-v36.so'),
    (
        'vendor/lib/hw/camera.amlogic.so',
        'vendor/lib/libscreencontrolservice.so'
    ): blob_fixup()
        .add_needed('libui_shim.so'),
}  # fmt: skip

module = ExtractUtilsModule(
    'gx-common',
    'amlogic',
    blob_fixups=blob_fixups,
    lib_fixups=lib_fixups,
    namespace_imports=namespace_imports,
)

if __name__ == '__main__':
    utils = ExtractUtils.device(module)
    utils.run()
