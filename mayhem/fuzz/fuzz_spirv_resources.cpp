// SPIR-V reflection: SPIRVShaderResources (SPIRV-Cross parse + Diligent resource/uniform-buffer
// reflection). The input is a SPIR-V module (little-endian 32-bit words).
#include <cstdint>
#include <cstring>
#include <vector>
#include "SPIRVShaderResources.hpp"
#include "DefaultRawMemoryAllocator.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::Init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::vector<uint32_t> SPIRV(size / 4);
    if (!SPIRV.empty()) memcpy(SPIRV.data(), data, SPIRV.size() * 4);
    SPIRVShaderResources::CreateInfo CI;
    CI.ShaderType                  = SHADER_TYPE_PIXEL;
    CI.Name                        = "fuzz";
    CI.CombinedSamplerSuffix       = "_sampler";
    CI.LoadShaderStageInputs       = true;
    CI.LoadUniformBufferReflection = true;
    try
    {
        std::string Entry;
        SPIRVShaderResources Res{DefaultRawMemoryAllocator::GetAllocator(), std::move(SPIRV), CI, &Entry};
        (void)Res.GetTotalResources();
        (void)Res.DumpResources();
    }
    catch (...)
    {
    }
    return 0;
}
