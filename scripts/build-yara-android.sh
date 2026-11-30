#!/usr/bin/env bash
set -euo pipefail

SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT}}"
NDK="${SDK}/ndk/27.2.12479018"
TOOLCHAIN="${NDK}/toolchains/llvm/prebuilt/linux-x86_64"
PREFIX="${GITHUB_WORKSPACE}/third_party/yara-android"
WORK="${RUNNER_TEMP}/yara-4.5.5-android"

sudo apt-get update
sudo apt-get install -y autoconf automake libtool flex bison pkg-config
mkdir -p "${RUNNER_TEMP}" "${PREFIX}"
curl -fsSL https://github.com/VirusTotal/yara/archive/refs/tags/v4.5.5.tar.gz -o "${RUNNER_TEMP}/yara.tar.gz"
mkdir -p "${WORK}"
tar -xzf "${RUNNER_TEMP}/yara.tar.gz" --strip-components=1 -C "${WORK}"
cd "${WORK}"
./bootstrap.sh

export CC="${TOOLCHAIN}/bin/aarch64-linux-android28-clang"
export AR="${TOOLCHAIN}/bin/llvm-ar"
export RANLIB="${TOOLCHAIN}/bin/llvm-ranlib"
export NM="${TOOLCHAIN}/bin/llvm-nm"
export STRIP="${TOOLCHAIN}/bin/llvm-strip"
export CFLAGS="-O2 -fPIC"
export CPPFLAGS=""
export LDFLAGS=""
export PKG_CONFIG_LIBDIR=""
./configure --host=aarch64-linux-android --prefix="${PREFIX}" --disable-shared --enable-static --without-crypto
make -j2
make install
cp COPYING "${PREFIX}/LICENSE" 2>/dev/null || cp COPYING.txt "${PREFIX}/LICENSE"
test -f "${PREFIX}/include/yara.h"
test -f "${PREFIX}/lib/libyara.a"
echo "YARA static library ready: ${PREFIX}/lib/libyara.a"
