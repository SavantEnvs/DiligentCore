// HLSL -> GLSL converter (HLSL2GLSLConverterImpl::Convert): tokenizer, parser, rewriter.
// Byte 0 picks the shader stage; the rest is the HLSL source.
#include <cstdint>
#include <string>
#include "HLSL2GLSLConverterImpl.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::Init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    static const SHADER_TYPE Types[] = {SHADER_TYPE_VERTEX, SHADER_TYPE_PIXEL, SHADER_TYPE_GEOMETRY,
                                        SHADER_TYPE_HULL, SHADER_TYPE_DOMAIN, SHADER_TYPE_COMPUTE};
    std::string Src(reinterpret_cast<const char*>(data) + 1, size - 1);
    HLSL2GLSLConverterImpl::ConversionAttribs Attribs;
    Attribs.HLSLSource         = Src.c_str();
    Attribs.NumSymbols         = Src.size();
    Attribs.EntryPoint         = "main";
    Attribs.ShaderType         = Types[data[0] % 6];
    Attribs.IncludeDefinitions = (data[0] & 0x80) != 0;
    Attribs.InputFileName      = "fuzz.hlsl";
    Attribs.UseInOutLocationQualifiers = (data[0] & 0x40) != 0;
    try
    {
        auto GLSL = HLSL2GLSLConverterImpl::GetInstance().Convert(Attribs);
        (void)GLSL;
    }
    catch (...)
    {
    }
    return 0;
}
