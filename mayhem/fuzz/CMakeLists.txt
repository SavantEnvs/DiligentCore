# Superproject for the DiligentCore fuzz harnesses: builds upstream's own CMake tree as a
# subdirectory (as DiligentEngine does) and adds one libFuzzer binary + one standalone
# reproducer per harness.
cmake_minimum_required(VERSION 3.20)
project(DiligentCoreFuzz C CXX)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. DiligentCore)

if(NOT DEFINED FUZZ_ENGINE_FLAGS)
    set(FUZZ_ENGINE_FLAGS "-fsanitize=fuzzer")
endif()
separate_arguments(FUZZ_ENGINE_FLAGS_LIST UNIX_COMMAND "${FUZZ_ENGINE_FLAGS}")

# Two UBSan checks are relaxed ONLY in the libraries that compile Common/interface/Serializer.hpp,
# for its two benign patterns: pointer-overflow (Serializer<Read>'s range check computes null+N on an
# empty blob, aborting fuzz_archive/fuzz_bytecode_cache on libFuzzer's first, empty input) and
# nonnull-attribute (Serializer<Write>::Copy calls memcpy(dst, nullptr, 0) for empty fields, so every
# valid archive aborts in MergeArchives/RemoveDeviceData and the archive seeds could not run).
# Every other library (HLSL2GLSL converter, ShaderTools, glslang, SPIRV-Cross, SPIRV-Tools, ...)
# keeps both checks. Set by build.sh only when sanitizers are on; a per-target compile option, so
# ccache hashes it.
if(FUZZ_SERIALIZER_UBSAN_RELAX)
    foreach(T Diligent-Common Diligent-GraphicsEngine Diligent-GraphicsEngineNextGenBase
              Diligent-GraphicsEngineVk-static Diligent-GraphicsTools Diligent-Archiver-static)
        if(TARGET ${T})
            target_compile_options(${T} PRIVATE -fno-sanitize=pointer-overflow,nonnull-attribute)
        endif()
    endforeach()
endif()

add_library(fuzz_standalone_main OBJECT $ENV{STANDALONE_FUZZ_MAIN})
set_source_files_properties($ENV{STANDALONE_FUZZ_MAIN} PROPERTIES LANGUAGE C)
add_library(fuzz_lsan_off OBJECT ${FUZZ_LSAN_OFF})

set(FUZZ_INCLUDES
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Graphics/HLSL2GLSLConverterLib/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Graphics/GraphicsEngine/include)

function(add_fuzzer NAME)
    foreach(KIND fuzz standalone)
        if(KIND STREQUAL "fuzz")
            set(T ${NAME})
        else()
            set(T ${NAME}-standalone)
        endif()
        add_executable(${T} ${CMAKE_CURRENT_SOURCE_DIR}/${NAME}.cpp $<TARGET_OBJECTS:fuzz_lsan_off>)
        target_include_directories(${T} PRIVATE ${FUZZ_INCLUDES})
        target_link_libraries(${T} PRIVATE Diligent-BuildSettings ${ARGN})
        if(KIND STREQUAL "fuzz")
            target_link_options(${T} PRIVATE ${FUZZ_ENGINE_FLAGS_LIST})
        else()
            target_sources(${T} PRIVATE $<TARGET_OBJECTS:fuzz_standalone_main>)
        endif()
        set_target_properties(${T} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/fuzzers)
    endforeach()
endfunction()

add_fuzzer(fuzz_hlsl2glsl       Diligent-HLSL2GLSLConverterLib Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
add_fuzzer(fuzz_shader_includes Diligent-ShaderTools Diligent-GraphicsTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
add_fuzzer(fuzz_glsl_utils      Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
add_fuzzer(fuzz_spirv_resources Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
add_fuzzer(fuzz_bytecode_cache  Diligent-GraphicsTools Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
add_fuzzer(fuzz_archive         Diligent-Archiver-static Diligent-GraphicsTools Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
# WGSL targets: ShaderTools compiles WGSLShaderResources/WGSLUtils only with WebGPU (dawn/tint) on.
add_fuzzer(fuzz_wgsl_resources Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
add_fuzzer(fuzz_spirv_to_wgsl  Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
add_fuzzer(fuzz_serialization_shader Diligent-Archiver-static Diligent-GraphicsTools Diligent-ShaderTools Diligent-GraphicsAccessories Diligent-Common Diligent-TargetPlatform)
