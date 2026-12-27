#!/bin/bash
# Builds the package from scratch -> out/010062B01525C000.dsmod.zip
# For the Android module too: NDK=/path/to/android-ndk-r28c ./build.sh
set -e; cd "$(dirname "$0")"; W=$PWD
get() { # folder url revision [only this path]
    [ -d "$1/.git" ] && return
    git init -q "$1"; git -C "$1" remote add origin "$2"
    [ -z "$4" ] || git -C "$1" sparse-checkout set "$4"
    git -C "$1" fetch -q --depth 1 --filter=blob:none origin "$3"; git -C "$1" -c advice.detachedHead=false checkout -q FETCH_HEAD
}
G=https://github.com
get eden-duo-companions $G/igawa6/eden-duo-companions 0c728fe1828e5f54c7ea336d3113bd513f20d943 &
get downloads/eden-duo $G/igawa6/eden-duo fffbf9975227d6688e2cb6a404764323c0b4b8d2 src &
get downloads/fmt $G/fmtlib/fmt 12.1.0 &
get downloads/json $G/nlohmann/json v3.12.0 include &
wait
C=eden-duo-companions
git -C $C apply --reverse --check "$W/overlay/companions.patch" 2>/dev/null || git -C $C apply "$W/overlay/companions.patch"
cp -r overlay/native overlay/packages $C/
make_module() { cmake -G Ninja -S $C/native/modules -B "$1" -DCMAKE_BUILD_TYPE=Release -DEDEN_P3P_STANDALONE=ON -DEDEN_SOURCE_ROOT="$W/downloads/eden-duo" \
    -DEDEN_FMT_INCLUDE_DIR="$W/downloads/fmt/include" -DEDEN_NLOHMANN_JSON_INCLUDE_DIR="$W/downloads/json/include" "${@:2}" >/dev/null; cmake --build "$1" --target dsmod-p4g; }
SO=010062B01525C000.so
make_module build-linux; strip --strip-all build-linux/$SO; MODS=(--module linux-x86_64="$W/build-linux/$SO")
c++ -std=c++20 -DFMT_HEADER_ONLY=1 -Idownloads/eden-duo/src -Idownloads/fmt/include -Idownloads/json/include $C/native/modules/p4g_module_test.cpp -o build-linux/test
build-linux/test
if [ -n "$NDK" ]; then
    make_module build-android -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_static
    "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip --strip-all build-android/$SO; MODS+=(--module android-arm64-v8a="$W/build-android/$SO")
fi
mkdir -p out; cd $C; python3 tools/build_dualscreen_package.py --package packages/Persona4Golden --output "$W/out" --version 0.12.17 --title-id 010062B01525C000 \
    "${MODS[@]}" --build-id 66B2B6D53549A6364A43F69E282E3882F4D7028E000000000000000000000000 --min-runtime 22
