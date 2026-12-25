#!/bin/bash
# Paketi sifirdan derler -> out/010062B01525C000.dsmod.zip
# Android modulu icin: NDK=/yol/android-ndk-r28c ./derle.sh
set -e; cd "$(dirname "$0")"; W=$PWD
al() { # klasor adres surum [yalniz su yol]
    [ -d "$1/.git" ] && return
    git init -q "$1"; git -C "$1" remote add origin "$2"
    [ -z "$4" ] || git -C "$1" sparse-checkout set "$4"
    git -C "$1" fetch -q --depth 1 --filter=blob:none origin "$3"; git -C "$1" -c advice.detachedHead=false checkout -q FETCH_HEAD
}
G=https://github.com
al eden-duo-companions $G/igawa6/eden-duo-companions 0c728fe1828e5f54c7ea336d3113bd513f20d943 &
al indir/eden-duo $G/igawa6/eden-duo fffbf9975227d6688e2cb6a404764323c0b4b8d2 src &
al indir/fmt $G/fmtlib/fmt 12.1.0 &
al indir/json $G/nlohmann/json v3.12.0 include &
wait
C=eden-duo-companions
git -C $C apply --reverse --check "$W/ek/companions.patch" 2>/dev/null || git -C $C apply "$W/ek/companions.patch"
cp -r ek/native ek/packages $C/
kur() { cmake -G Ninja -S $C/native/modules -B "$1" -DCMAKE_BUILD_TYPE=Release -DEDEN_P3P_STANDALONE=ON -DEDEN_SOURCE_ROOT="$W/indir/eden-duo" \
    -DEDEN_FMT_INCLUDE_DIR="$W/indir/fmt/include" -DEDEN_NLOHMANN_JSON_INCLUDE_DIR="$W/indir/json/include" "${@:2}" >/dev/null; cmake --build "$1" --target dsmod-p4g; }
SO=010062B01525C000.so
kur build-linux; strip --strip-all build-linux/$SO; MODS=(--module linux-x86_64="$W/build-linux/$SO")
c++ -std=c++20 -DFMT_HEADER_ONLY=1 -Iindir/eden-duo/src -Iindir/fmt/include -Iindir/json/include $C/native/modules/p4g_module_test.cpp -o build-linux/test && build-linux/test
if [ -n "$NDK" ]; then
    kur build-android -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_static
    "$NDK"/toolchains/llvm/prebuilt/*/bin/llvm-strip --strip-all build-android/$SO; MODS+=(--module android-arm64-v8a="$W/build-android/$SO")
fi
mkdir -p out; cd $C; python3 tools/build_dualscreen_package.py --package packages/Persona4Golden --output "$W/out" --version 0.3.1 --title-id 010062B01525C000 \
    "${MODS[@]}" --build-id 66B2B6D53549A6364A43F69E282E3882F4D7028E000000000000000000000000 --min-runtime 22
