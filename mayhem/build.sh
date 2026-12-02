#!/usr/bin/env bash
# mayhem/build.sh — DiligentCore: sanitized fuzz harnesses + the upstream DiligentCoreTest suite.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${DEPS:=/opt/toolchains/deps}"
export CC CXX
cd "$SRC"

# 0) ThirdParty/ submodules come from the in-image cache (mayhem/Dockerfile fetched each at the
#    commit upstream's tree pins). Point each empty submodule directory at it; idempotent.
link_dep() { # <ThirdParty dir> <cache dir>
    local dst="ThirdParty/$1" src="$DEPS/$2/src"
    [ -d "$src" ] || { echo "missing dependency cache $src" >&2; exit 1; }
    if [ -L "$dst" ]; then return; fi
    if [ -d "$dst" ] && [ -n "$(ls -A "$dst")" ]; then return; fi   # a real checkout (submodule init'ed)
    rmdir "$dst" 2>/dev/null || true
    ln -s "$src" "$dst"
}
link_dep glslang        glslang-e1b562a8bed273a02f30b59b66a5d499793cede5
link_dep SPIRV-Cross    SPIRV-Cross-f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7
link_dep SPIRV-Tools    SPIRV-Tools-cdeeb00745af6384d650807cf804a23a35cc7550
link_dep SPIRV-Headers  SPIRV-Headers-496543121ce6419f23d6fa5d7194ba66c36212d2
link_dep googletest     googletest-988ea2c1798de7779f656df2281dd36d6039a17a
link_dep Vulkan-Headers Vulkan-Headers-6802bb4733b63ed5efd3adb308a6c885ef180ea1
link_dep volk           volk-54fc0d7a72887cbfc5b030d26897b2b40ac53fb8
link_dep xxHash         xxHash-680bf463fa1ca0461b9a7c2dab7556e1f54cf4cf

# Headless subset: Vulkan on (it gates the SPIR-V toolchain, HLSL2GLSL converter and Archiver),
# every other backend off; WebGPU (dawn/tint) off here, on for the fuzz build only (below).
COMMON=(-G Ninja -DDILIGENT_NO_OPENGL=ON -DDILIGENT_NO_DIRECT3D11=ON -DDILIGENT_NO_DIRECT3D12=ON
        -DDILIGENT_NO_METAL=ON -DDILIGENT_NO_WEBGPU=ON -DDILIGENT_NO_SUPER_RESOLUTION=ON
        -DDILIGENT_NO_FORMAT_VALIDATION=ON -DDILIGENT_USE_OPENXR=OFF
        # abseil is a CMake FetchContent dependency: resolve it from the in-image cache, never the network.
        -DFETCHCONTENT_FULLY_DISCONNECTED=ON
        "-DFETCHCONTENT_SOURCE_DIR_ABSEIL-CPP=$DEPS/abseil-cpp-af5aede14a0b4013be6890148d34e0fd7b1fac69/src")

# 1) Fuzz build: the whole project (and its bundled third-party code) with sanitizers + DWARF 3.
#    Release without -DNDEBUG so assertions stay live.
# glslang and SPIRV-Tools build with -fno-rtti; UBSan's vptr check needs RTTI (it references
# typeinfo the libraries never emit), so that check is relaxed project-wide. pointer-overflow and
# nonnull-attribute are relaxed only in the libraries that compile Serializer.hpp
# (FUZZ_SERIALIZER_UBSAN_RELAX, see mayhem/fuzz/CMakeLists.txt for the two benign patterns).
SAN="$SANITIZER_FLAGS"; NOPO=OFF
if [ -n "$SAN" ]; then SAN="$SAN -fno-sanitize=vptr"; NOPO=ON; fi
FLAGS="$SAN -fsanitize=fuzzer-no-link $DEBUG_FLAGS -Wno-error"
# Two sanitized trees, both from mayhem/fuzz:
#  - build-fuzz: WebGPU off, the seven non-WGSL targets.
#  - build-fuzz-wgsl: WebGPU on (after COMMON's OFF switch, so it wins), only the two WGSL targets.
#    ShaderTools then compiles the WGSL reflection and SPIR-V->WGSL code against Tint, resolved from
#    the cached dawn tree. Only libtint is built there: with WebGPU on, the Archiver links
#    GraphicsEngineWebGPU + dawn_native, which made the CI image build run for hours, so the
#    Archiver-based targets stay in the WebGPU-off tree.
#    Release keeps assertions live (no -DNDEBUG); dawn requires DAWN_ALWAYS_ASSERT for that combination.
WEBGPU=(-DDILIGENT_NO_WEBGPU=OFF -DDAWN_ALWAYS_ASSERT=ON
        "-DFETCHCONTENT_SOURCE_DIR_DAWN=$DEPS/dawn-215ed78cf911594b1ecbf8d4dd2bf3ecc3ba55af/src")
fuzz_tree() { # <build dir> <extra cmake args array name> <targets...>
    local dir="$1"; local -n extra="$2"; shift 2
    local tgts=(); for t in "$@"; do tgts+=("$t" "$t-standalone"); done
    cmake -S mayhem/fuzz -B "$dir" "${COMMON[@]}" "${extra[@]}" -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_C_FLAGS="$FLAGS" -DCMAKE_CXX_FLAGS="$FLAGS" \
          -DCMAKE_C_FLAGS_RELEASE="-O1" -DCMAKE_CXX_FLAGS_RELEASE="-O1" \
          -DCMAKE_EXE_LINKER_FLAGS="$SAN" \
          -DFUZZ_ENGINE_FLAGS="$LIB_FUZZING_ENGINE" -DDILIGENT_BUILD_TESTS=OFF \
          -DFUZZ_SERIALIZER_UBSAN_RELAX=$NOPO \
          -DFUZZ_LSAN_OFF="$SRC/mayhem/lsan_off.cc"   # linked into every fuzz + standalone binary (LSan off)
    cmake --build "$dir" -j"$MAYHEM_JOBS" --target "${tgts[@]}"
    for t in "${tgts[@]}"; do cp -f "$dir/fuzzers/$t" "/mayhem/$t"; done
}
NONE=()
fuzz_tree mayhem/build-fuzz NONE fuzz_hlsl2glsl fuzz_shader_includes fuzz_glsl_utils \
          fuzz_spirv_resources fuzz_bytecode_cache fuzz_archive fuzz_serialization_shader
fuzz_tree mayhem/build-fuzz-wgsl WEBGPU fuzz_wgsl_resources fuzz_spirv_to_wgsl

# 2) Test build: upstream's DiligentCoreTest (gtest) with the project's normal flags.
cmake -S . -B mayhem/build-tests "${COMMON[@]}" -DCMAKE_BUILD_TYPE=Release -DDILIGENT_BUILD_TESTS=ON \
      -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS -Wno-error"
cmake --build mayhem/build-tests -j"$MAYHEM_JOBS" --target DiligentCoreTest
