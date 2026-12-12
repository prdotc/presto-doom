#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cmake -S build/picotool -B build/picotool-native -DPICO_SDK_PATH="$PWD/build/pico-sdk" \
    -DPICOTOOL_NO_LIBUSB=1 -DCMAKE_INSTALL_PREFIX="$PWD/build/host"
cmake --build build/picotool-native --parallel
cmake --install build/picotool-native
cmake -S . -B build/device -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_PREFIX_PATH="$PWD/build/host"
cmake --build build/device --parallel
build/host/bin/picotool info build/device/presto_display_check.uf2
