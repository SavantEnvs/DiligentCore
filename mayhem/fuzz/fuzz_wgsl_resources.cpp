// WGSL reflection: WGSLShaderResources, which parses the source with Tint's WGSL reader, reads
// Diligent's appended reflection metadata (ParseWGSLShaderReflection) and reflects the resources
// through Tint's inspector. ShaderWebGPUImpl constructs it the same way from user WGSL
// (ShaderCreateInfo::Source with SHADER_SOURCE_LANGUAGE_WGSL). The input is WGSL text.
#include <cstdint>
#include <string>
#include "WGSLShaderResources.hpp"
#include "DefaultRawMemoryAllocator.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::Init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const std::string WGSL(reinterpret_cast<const char*>(data), size);
    try
    {
        // Arguments as ShaderWebGPUImpl passes them for a WGSL shader with combined samplers,
        // the default "main" entry point, an emulated array index suffix and UB reflection.
        WGSLShaderResources Res{DefaultRawMemoryAllocator::GetAllocator(), WGSL, SHADER_SOURCE_LANGUAGE_WGSL,
                                "fuzz", "_sampler", "main", "_idx", true, nullptr};
        (void)Res.GetEntryPoint();
        (void)Res.DumpResources();
    }
    catch (...)
    {
    }
    return 0;
}
