// GLSL text utilities: #extension scanning (GetGLSLExtensions), image-format comment parsing
// (ExtractGLSLImageFormatFromComment) and GLSL source assembly (BuildGLSLSourceString) for Vulkan.
#include <cstdint>
#include <string>
#include "GLSLUtils.hpp"
#include "GLSLParsingTools.hpp"
#include "fuzz_common.hpp"
using namespace Diligent;

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::Init(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    std::string S(reinterpret_cast<const char*>(data), size);
    // GetGLSLExtensions is called the way its only in-tree caller calls it
    // (Graphics/Archiver/src/Archiver_GL.cpp:69, GetGLSLExtensions(ShaderCI.GLSLExtensions)):
    // a NUL-terminated C string with SourceLen defaulted to 0, which the function resolves with
    // strlen (GLSLUtils.cpp:413-414). That contract never puts a NUL byte inside [Source, End).
    //
    // Known upstream hang (recorded in the PR, not guarded): with an explicit SourceLen that spans a
    // NUL byte, Parsing::SkipLine (Common/interface/ParsingTools.hpp:95) stops at '\0' without
    // advancing, so Parsing::FindNextPreprocessorDirective (ParsingTools.hpp:1462) loops forever.
    // It is driven by the NUL byte alone, at any length. Reproducer:
    //     GetGLSLExtensions("#ve\0sion 450\n", 13);   // never returns
    // Passing S.size() here made almost every mutated input hit it (~18 exec/s, run #4 starved).
    auto Ext = GetGLSLExtensions(S.c_str());
    (void)Ext;
    (void)Parsing::ExtractGLSLImageFormatFromComment(S.begin(), S.end());

    ShaderCreateInfo ShaderCI;
    ShaderCI.Source         = S.c_str();
    ShaderCI.SourceLength   = S.size();
    ShaderCI.SourceLanguage = SHADER_SOURCE_LANGUAGE_GLSL;
    ShaderCI.Desc.ShaderType = SHADER_TYPE_PIXEL;
    ShaderCI.Desc.Name       = "fuzz";
    ShaderCI.EntryPoint      = "main";
    GraphicsAdapterInfo AdapterInfo;
    DeviceFeatures      Features;
    BuildGLSLSourceStringAttribs Attribs{ShaderCI, AdapterInfo, Features};
    Attribs.DeviceType = RENDER_DEVICE_TYPE_VULKAN;
    try
    {
        auto GLSL = BuildGLSLSourceString(Attribs);
        (void)GLSL;
    }
    catch (...)
    {
    }
    return 0;
}
