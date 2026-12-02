// ISerializationDevice::CreateShader: the offline shader compile path the Archiver uses
// (HLSL -> SPIR-V or GLSL -> SPIR-V through glslang, then SPIR-V reflection) for Vulkan.
// Input byte 0 selects the source language (bit 0: 0 = HLSL, 1 = GLSL) and bits 1-3 the
// shader stage; the rest is the shader source text.
#include <cstdint>
#include <string>
#include "ArchiverFactory.h"
#include "ArchiverFactoryLoader.h"
#include "SerializationDevice.h"
#include "RefCntAutoPtr.hpp"
#include "ShaderSourceFactoryUtils.h"
#include "fuzz_common.hpp"
using namespace Diligent;

static ISerializationDevice*            Device;
static IShaderSourceInputStreamFactory* Includes;

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    fuzz::Init();
    IArchiverFactory* Factory = GetArchiverFactory();
    Factory->SetMessageCallback(fuzz::QuietCallback);
    Factory->SetBreakOnError(false);
    SerializationDeviceCreateInfo CI; // no async compilation threads: every compile is synchronous
    Factory->CreateSerializationDevice(CI, &Device);
    // A source with #include needs an input stream factory (GLSLangUtils DEV_CHECK_ERRs on null).
    // Give it an empty in-memory one, read-only, so every #include fails cleanly and no input
    // depends on files on disk.
    MemoryShaderSourceFactoryCreateInfo MCI{nullptr, 0};
    CreateMemoryShaderSourceFactory(MCI, &Includes);
    return (Device != nullptr && Includes != nullptr) ? 0 : 1;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) return -1;
    static const SHADER_TYPE Stages[] = {SHADER_TYPE_PIXEL, SHADER_TYPE_VERTEX, SHADER_TYPE_COMPUTE, SHADER_TYPE_GEOMETRY,
                                         SHADER_TYPE_HULL, SHADER_TYPE_DOMAIN, SHADER_TYPE_PIXEL, SHADER_TYPE_VERTEX};
    const uint8_t Sel = data[0];
    std::string   Src(reinterpret_cast<const char*>(data + 1), size - 1);

    ShaderCreateInfo ShaderCI;
    ShaderCI.Source                      = Src.c_str();
    ShaderCI.SourceLength                = Src.size();
    ShaderCI.SourceLanguage              = (Sel & 1) ? SHADER_SOURCE_LANGUAGE_GLSL : SHADER_SOURCE_LANGUAGE_HLSL;
    ShaderCI.Desc.ShaderType             = Stages[(Sel >> 1) & 7];
    ShaderCI.Desc.Name                   = "fuzz";
    ShaderCI.Desc.UseCombinedTextureSamplers = true;
    ShaderCI.EntryPoint                  = "main";
    ShaderCI.pShaderSourceStreamFactory  = Includes;

    ShaderArchiveInfo ArchiveInfo;
    ArchiveInfo.DeviceFlags = ARCHIVE_DEVICE_DATA_FLAG_VULKAN;
    RefCntAutoPtr<IShader> pShader;
    try
    {
        Device->CreateShader(ShaderCI, ArchiveInfo, &pShader);
    }
    catch (...)
    {
    }
    return 0;
}
