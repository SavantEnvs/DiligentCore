// Shader preprocessor: #include resolution (ProcessShaderIncludes / UnrollShaderIncludes) and
// GLSL/HLSL directive scanning, through an in-memory shader source factory.
// The input is split at the first 0x00 byte: before it is "main.hlsl", after it is "inc.h"
// (also reachable as "dir/inc.h").
#include <cstdint>
#include <cstring>
#include <string>
#include "ShaderToolsCommon.hpp"
#include "ShaderSourceFactoryUtils.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::Init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const char* p   = reinterpret_cast<const char*>(data);
    const void* sep = memchr(p, 0, size);
    size_t      n   = sep ? static_cast<const char*>(sep) - p : size;
    std::string Main(p, n);
    std::string Inc = sep ? std::string(p + n + 1, size - n - 1) : std::string();

    auto pFactory = CreateMemoryShaderSourceFactory({{"main.hlsl", Main.c_str(), static_cast<Uint32>(Main.size())},
                                                     {"inc.h", Inc.c_str(), static_cast<Uint32>(Inc.size())},
                                                     {"dir/inc.h", Inc.c_str(), static_cast<Uint32>(Inc.size())}},
                                                    true);
    ShaderCreateInfo CI;
    CI.FilePath                   = "main.hlsl";
    CI.pShaderSourceStreamFactory = pFactory;
    CI.SourceLanguage             = SHADER_SOURCE_LANGUAGE_HLSL;

    size_t Total = 0;
    ProcessShaderIncludes(CI, [&](const ShaderIncludePreprocessInfo& Info) { Total += Info.SourceLength; });
    try
    {
        std::string Unrolled = UnrollShaderIncludes(CI);
        (void)ParseShaderSourceLanguageDefinition(Unrolled);
    }
    catch (...)
    {
    }
    (void)Total;
    return 0;
}
