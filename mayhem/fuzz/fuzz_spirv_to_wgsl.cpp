// SPIR-V -> WGSL: ConvertSPIRVtoWGSL (Tint's SPIR-V reader + WGSL writer, plus Diligent's
// resource-name and uniform-buffer reflection preservation), then WGSLShaderResources over the
// result, as ShaderWebGPUImpl does for HLSL/GLSL shaders compiled to SPIR-V. The input is a
// SPIR-V module (little-endian 32-bit words).
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "WGSLUtils.hpp"
#include "WGSLShaderResources.hpp"
#include "DefaultRawMemoryAllocator.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::Init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::vector<uint32_t> SPIRV(size / 4);
    if (!SPIRV.empty()) memcpy(SPIRV.data(), data, SPIRV.size() * 4);
    try
    {
        const std::string WGSL = ConvertSPIRVtoWGSL(SPIRV, true);
        if (WGSL.empty())
            return 0;
        WGSLShaderResources Res{DefaultRawMemoryAllocator::GetAllocator(), WGSL, SHADER_SOURCE_LANGUAGE_HLSL,
                                "fuzz", "_sampler", nullptr, nullptr, true, nullptr};
        (void)Res.DumpResources();
    }
    catch (...)
    {
    }
    return 0;
}
